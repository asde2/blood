// Instruments and effects of other people: VST3 and CLAP. The editor makes whole sounds with them,
// it does not play them live, so everything happens on one thread and nothing has to hurry.
#ifdef _WIN32
#include <windows.h>
#include <ole2.h>
#else
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <stdint.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "vst3_c_api.h"
#include "clap.h"

#define RATE 44100.0
#define BLOCK 512
#define MOST_BUSES 32
#define MOST_CHANNELS 32
#define SC SMTG_STDMETHODCALLTYPE
#define OK Steinberg_kResultOk
#define NO Steinberg_kNotImplemented
#define V(o) ((o)->lpVtbl)

typedef struct Module {
    struct Module* next;
    char path[1024];
    Steinberg_IPluginFactory* vst;
    const clap_plugin_factory_t* clap;
} Module;

typedef struct { uint32_t id; double v; } Change;

typedef struct Plug {
    int used, instrument, dirty;
    char name[256];
    // One of the two kinds.
    Steinberg_Vst_IComponent* part;
    Steinberg_Vst_IAudioProcessor* maker;
    Steinberg_Vst_IEditController* knobs;
    int own_knobs;
    Steinberg_IPlugView* view;
    const clap_plugin_t* clap;
    const clap_plugin_params_t* clap_knobs;
    const clap_plugin_state_t* clap_state;
    const clap_plugin_gui_t* clap_view;
    clap_host_t host;
    int wants_main;
    // Knobs turned in the window that the part that sounds has not heard of yet.
    Change* news;
    int news_count, news_room;
#ifdef _WIN32
    HWND window;
#endif
} Plug;

#define MOST_PLUGS 64
static Plug g_plugs[MOST_PLUGS];
static Module* g_modules;
static char g_error[300];
static int g_sounding;

// A small snprintf: %s, %d, %lu and %.*s with a number or a star. Compilers for Windows disagree about the real one.
static int form(char* out, size_t cap, const char* f, ...) {
    va_list a;
    va_start(a, f);
    size_t n = 0;
    for (; *f; f++) {
        char digits[24];
        const char* from = f;
        size_t len = 1;
        if (*f == '%') {
            size_t most = (size_t)-1;
            f++;
            if (*f == '.') {
                f++;
                if (*f == '*') { most = (size_t)va_arg(a, int); f++; } else for (most = 0; *f >= '0' && *f <= '9'; f++) most = most * 10 + (size_t)(*f - '0');
            }
            if (*f == 's') {
                from = va_arg(a, const char*);
                for (len = 0; len < most && from[len]; len++) {}
            } else {
                long v = *f == 'l' ? (long)va_arg(a, unsigned long) : va_arg(a, int);
                if (*f == 'l') f++;
                int minus = v < 0;
                unsigned long u = minus ? 0ul - (unsigned long)v : (unsigned long)v;
                size_t at = sizeof(digits);
                do digits[--at] = (char)('0' + u % 10); while (u /= 10);
                if (minus) digits[--at] = '-';
                from = digits + at;
                len = sizeof(digits) - at;
            }
        }
        for (size_t k = 0; k < len; k++) if (n + 1 < cap) out[n++] = from[k];
    }
    va_end(a);
    if (cap) out[n] = 0;
    return (int)n;
}

// Some plugins move the whole program into their own folder, and files of the project would go there.
// The editor says where its home is, and after everything a plugin does we come back.
#ifdef _WIN32
static wchar_t g_home[1024];
void brack_home(int32_t here) { if (!here || !GetCurrentDirectoryW(1024, g_home)) g_home[0] = 0; }
static void back(void) {
    wchar_t now[1024];
    if (g_home[0] && (!GetCurrentDirectoryW(1024, now) || wcscmp(now, g_home))) SetCurrentDirectoryW(g_home);
}
#else
static char g_home[1024];
void brack_home(int32_t here) { if (!here || !getcwd(g_home, sizeof(g_home))) g_home[0] = 0; }
static void back(void) { if (g_home[0] && chdir(g_home)) g_home[0] = 0; }
#endif

static void say(const char* text) { form(g_error, sizeof(g_error), "%s", text); }

static Plug* plug(int32_t h) { return h > 0 && h <= MOST_PLUGS && g_plugs[h - 1].used ? &g_plugs[h - 1] : NULL; }

static void turned(Plug* p, uint32_t id, double v) {
    p->dirty = 1;
    for (int k = 0; k < p->news_count; k++) if (p->news[k].id == id) { p->news[k].v = v; return; }
    if (p->news_count == p->news_room) {
        int room = p->news_room ? p->news_room * 2 : 64;
        Change* n = (Change*)realloc(p->news, (size_t)room * sizeof(Change));
        if (!n) return;
        p->news = n;
        p->news_room = room;
    }
    p->news[p->news_count].id = id;
    p->news[p->news_count++].v = v;
}

static int32_t give(const char* text, uint8_t* out, int32_t cap) {
    int32_t n = (int32_t)strlen(text);
    if (n > cap) n = cap;
    memcpy(out, text, (size_t)n);
    return n;
}

// UTF-16 as VST3 has it to UTF-8.
static void narrow(const Steinberg_Vst_TChar* from, char* out, size_t cap) {
    size_t n = 0;
    for (int k = 0; k < 128 && from[k] && n + 4 < cap; k++) {
        uint32_t c = (uint16_t)from[k];
        if (c >= 0xD800 && c < 0xDC00 && k + 1 < 128) c = 0x10000 + ((c - 0xD800) << 10) + ((uint16_t)from[++k] - 0xDC00);
        if (c < 0x80) out[n++] = (char)c;
        else if (c < 0x800) { out[n++] = (char)(0xC0 | c >> 6); out[n++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { out[n++] = (char)(0xE0 | c >> 12); out[n++] = (char)(0x80 | (c >> 6 & 63)); out[n++] = (char)(0x80 | (c & 63)); }
        else { out[n++] = (char)(0xF0 | c >> 18); out[n++] = (char)(0x80 | (c >> 12 & 63)); out[n++] = (char)(0x80 | (c >> 6 & 63)); out[n++] = (char)(0x80 | (c & 63)); }
    }
    out[n] = 0;
}

static int same(const Steinberg_TUID a, const Steinberg_TUID b) { return !memcmp(a, b, 16); }

// Objects that live as long as the program are never counted.
static Steinberg_uint32 SC stays(void* self) { (void)self; return 1; }

// --- What a VST3 plugin asks of us -------------------------------------------------------------------

typedef struct { char id[64]; int kind; int64_t i; double f; void* data; uint32_t size; } Attribute;
typedef struct Message {
    Steinberg_Vst_IMessageVtbl* lpVtbl;
    struct Attributes { Steinberg_Vst_IAttributeListVtbl* lpVtbl; } list;
    int refs, alone;
    char id[128];
    Attribute* all;
    int count;
} Message;

#define FROM_LIST(p) ((Message*)((char*)(p) - offsetof(Message, list)))

static Steinberg_uint32 SC message_add(void* self) { return (Steinberg_uint32)++((Message*)self)->refs; }
static Steinberg_uint32 SC message_drop(void* self) {
    Message* m = (Message*)self;
    if (--m->refs > 0) return (Steinberg_uint32)m->refs;
    for (int k = 0; k < m->count; k++) free(m->all[k].data);
    free(m->all);
    free(m);
    return 0;
}
static Steinberg_tresult SC message_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_Vst_IMessage_iid)) { message_add(self); *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Steinberg_FIDString SC message_id(void* self) { return ((Message*)self)->id; }
static void SC message_set_id(void* self, Steinberg_FIDString id) { form(((Message*)self)->id, 128, "%s", id ? id : ""); }
static struct Steinberg_Vst_IAttributeList* SC message_list(void* self) { return (struct Steinberg_Vst_IAttributeList*)&((Message*)self)->list; }

static Steinberg_uint32 SC list_add(void* self) { return message_add(FROM_LIST(self)); }
static Steinberg_uint32 SC list_drop(void* self) { return message_drop(FROM_LIST(self)); }
static Steinberg_tresult SC list_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_Vst_IAttributeList_iid)) { list_add(self); *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Attribute* list_find(void* self, const char* id, int make) {
    Message* m = FROM_LIST(self);
    for (int k = 0; k < m->count; k++) if (!strcmp(m->all[k].id, id)) return &m->all[k];
    if (!make) return NULL;
    Attribute* n = (Attribute*)realloc(m->all, sizeof(Attribute) * (size_t)(m->count + 1));
    if (!n) return NULL;
    m->all = n;
    memset(&n[m->count], 0, sizeof(Attribute));
    form(n[m->count].id, 64, "%s", id);
    return &n[m->count++];
}
static Steinberg_tresult list_put(void* self, const char* id, int kind, const void* data, uint32_t size) {
    Attribute* a = list_find(self, id, 1);
    void* copy = malloc(size ? size : 1);
    if (!a || !copy) return Steinberg_kOutOfMemory;
    memcpy(copy, data, size);
    free(a->data);
    a->data = copy;
    a->size = size;
    a->kind = kind;
    return OK;
}
static Steinberg_tresult SC list_set_int(void* self, const char* id, Steinberg_int64 v) { Attribute* a = list_find(self, id, 1); if (!a) return Steinberg_kOutOfMemory; a->kind = 1; a->i = v; return OK; }
static Steinberg_tresult SC list_get_int(void* self, const char* id, Steinberg_int64* v) { Attribute* a = list_find(self, id, 0); if (!a || a->kind != 1) return Steinberg_kResultFalse; *v = a->i; return OK; }
static Steinberg_tresult SC list_set_float(void* self, const char* id, double v) { Attribute* a = list_find(self, id, 1); if (!a) return Steinberg_kOutOfMemory; a->kind = 2; a->f = v; return OK; }
static Steinberg_tresult SC list_get_float(void* self, const char* id, double* v) { Attribute* a = list_find(self, id, 0); if (!a || a->kind != 2) return Steinberg_kResultFalse; *v = a->f; return OK; }
static Steinberg_tresult SC list_set_text(void* self, const char* id, const Steinberg_Vst_TChar* s) {
    uint32_t n = 0;
    while (s[n]) n++;
    return list_put(self, id, 3, s, (n + 1) * 2);
}
static Steinberg_tresult SC list_get_text(void* self, const char* id, Steinberg_Vst_TChar* s, Steinberg_uint32 size) {
    Attribute* a = list_find(self, id, 0);
    if (!a || a->kind != 3 || size < 2) return Steinberg_kResultFalse;
    uint32_t n = a->size < size ? a->size : size;
    memcpy(s, a->data, n);
    s[n / 2 - 1] = 0;
    return OK;
}
static Steinberg_tresult SC list_set_bytes(void* self, const char* id, const void* d, Steinberg_uint32 size) { return list_put(self, id, 4, d, size); }
static Steinberg_tresult SC list_get_bytes(void* self, const char* id, const void** d, Steinberg_uint32* size) {
    Attribute* a = list_find(self, id, 0);
    if (!a || a->kind != 4) return Steinberg_kResultFalse;
    *d = a->data;
    *size = a->size;
    return OK;
}
static Steinberg_Vst_IMessageVtbl g_message_calls = { message_query, message_add, message_drop, message_id, message_set_id, message_list };
static Steinberg_Vst_IAttributeListVtbl g_list_calls = { list_query, list_add, list_drop, list_set_int, list_get_int, list_set_float, list_get_float, list_set_text, list_get_text, list_set_bytes, list_get_bytes };

static Steinberg_tresult SC app_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_Vst_IHostApplication_iid)) { *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Steinberg_tresult SC app_name(void* self, Steinberg_Vst_String128 name) {
    (void)self;
    const char* n = "Blood engine";
    for (int k = 0; k < 13; k++) name[k] = (Steinberg_Vst_TChar)n[k];
    return OK;
}
static Steinberg_tresult SC app_make(void* self, Steinberg_TUID cid, Steinberg_TUID iid, void** obj) {
    (void)self;
    (void)iid;
    *obj = NULL;
    int list = same(cid, Steinberg_Vst_IAttributeList_iid);
    if (!list && !same(cid, Steinberg_Vst_IMessage_iid)) return Steinberg_kNoInterface;
    Message* m = (Message*)calloc(1, sizeof(Message));
    if (!m) return Steinberg_kOutOfMemory;
    m->lpVtbl = &g_message_calls;
    m->list.lpVtbl = &g_list_calls;
    m->refs = 1;
    *obj = list ? (void*)&m->list : (void*)m;
    return OK;
}
static Steinberg_Vst_IHostApplicationVtbl g_app_calls = { app_query, stays, stays, app_name, app_make };
static Steinberg_Vst_IHostApplication g_app = { &g_app_calls };

// The window of a plugin tells which knob was turned. One such object for every plugin.
typedef struct { Steinberg_Vst_IComponentHandlerVtbl* lpVtbl; Plug* plug; } Handler;
static Handler g_handlers[MOST_PLUGS];
static Steinberg_tresult SC handler_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_Vst_IComponentHandler_iid)) { *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Steinberg_tresult SC handler_begin(void* self, Steinberg_Vst_ParamID id) { (void)self; (void)id; return OK; }
static Steinberg_tresult SC handler_edit(void* self, Steinberg_Vst_ParamID id, Steinberg_Vst_ParamValue v) { turned(((Handler*)self)->plug, id, v); return OK; }
static Steinberg_tresult SC handler_restart(void* self, Steinberg_int32 flags) { (void)flags; ((Handler*)self)->plug->dirty = 1; return OK; }
static Steinberg_Vst_IComponentHandlerVtbl g_handler_calls = { handler_query, stays, stays, handler_begin, handler_edit, handler_begin, handler_restart };

// A piece of memory that looks like a file.
typedef struct { Steinberg_IBStreamVtbl* lpVtbl; uint8_t* data; int64_t size, room, at; } Stream;
static Steinberg_tresult SC stream_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_IBStream_iid)) { *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Steinberg_tresult SC stream_read(void* self, void* out, Steinberg_int32 n, Steinberg_int32* did) {
    Stream* s = (Stream*)self;
    int64_t k = s->size - s->at;
    if (k > n) k = n;
    if (k < 0) k = 0;
    if (k > 0) memcpy(out, s->data + s->at, (size_t)k);
    s->at += k;
    if (did) *did = (Steinberg_int32)k;
    return OK;
}
static Steinberg_tresult SC stream_write(void* self, void* from, Steinberg_int32 n, Steinberg_int32* did) {
    Stream* s = (Stream*)self;
    if (n < 0) return Steinberg_kInvalidArgument;
    if (s->at + n > s->room) {
        int64_t room = (s->at + n) * 2 + 1024;
        uint8_t* d = (uint8_t*)realloc(s->data, (size_t)room);
        if (!d) return Steinberg_kOutOfMemory;
        s->data = d;
        s->room = room;
    }
    if (s->at > s->size) memset(s->data + s->size, 0, (size_t)(s->at - s->size));
    memcpy(s->data + s->at, from, (size_t)n);
    s->at += n;
    if (s->at > s->size) s->size = s->at;
    if (did) *did = n;
    return OK;
}
static Steinberg_tresult SC stream_seek(void* self, Steinberg_int64 to, Steinberg_int32 way, Steinberg_int64* now) {
    Stream* s = (Stream*)self;
    int64_t at = way == 1 ? s->at + to : way == 2 ? s->size + to : to;
    if (at < 0) return Steinberg_kInvalidArgument;
    s->at = at;
    if (now) *now = at;
    return OK;
}
static Steinberg_tresult SC stream_tell(void* self, Steinberg_int64* at) { *at = ((Stream*)self)->at; return OK; }
static Steinberg_IBStreamVtbl g_stream_calls = { stream_query, stays, stays, stream_read, stream_write, stream_seek, stream_tell };

// Turned knobs and notes of one block.
typedef struct { Steinberg_Vst_IParamValueQueueVtbl* lpVtbl; uint32_t id; double v; } Queue;
typedef struct { Steinberg_Vst_IParameterChangesVtbl* lpVtbl; Queue* all; int count; } Changes;
static Steinberg_tresult SC none_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid)) { *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Steinberg_Vst_ParamID SC queue_id(void* self) { return ((Queue*)self)->id; }
static Steinberg_int32 SC queue_count(void* self) { (void)self; return 1; }
static Steinberg_tresult SC queue_point(void* self, Steinberg_int32 k, Steinberg_int32* at, Steinberg_Vst_ParamValue* v) {
    if (k) return Steinberg_kInvalidArgument;
    *at = 0;
    *v = ((Queue*)self)->v;
    return OK;
}
static Steinberg_tresult SC queue_add(void* self, Steinberg_int32 at, Steinberg_Vst_ParamValue v, Steinberg_int32* k) { (void)self; (void)at; (void)v; if (k) *k = 0; return OK; }
static Steinberg_Vst_IParamValueQueueVtbl g_queue_calls = { none_query, stays, stays, queue_id, queue_count, queue_point, queue_add };
static Queue g_sink = { &g_queue_calls, 0, 0.0 };
static Steinberg_int32 SC changes_count(void* self) { return ((Changes*)self)->count; }
static struct Steinberg_Vst_IParamValueQueue* SC changes_at(void* self, Steinberg_int32 k) {
    Changes* c = (Changes*)self;
    return k < 0 || k >= c->count ? NULL : (struct Steinberg_Vst_IParamValueQueue*)&c->all[k];
}
static struct Steinberg_Vst_IParamValueQueue* SC changes_add(void* self, const Steinberg_Vst_ParamID* id, Steinberg_int32* k) {
    (void)self;
    g_sink.id = *id;
    if (k) *k = 0;
    return (struct Steinberg_Vst_IParamValueQueue*)&g_sink;
}
static Steinberg_Vst_IParameterChangesVtbl g_changes_calls = { none_query, stays, stays, changes_count, changes_at, changes_add };

typedef struct { Steinberg_Vst_IEventListVtbl* lpVtbl; struct Steinberg_Vst_Event all[256]; int count; } Events;
static Steinberg_int32 SC events_count(void* self) { return ((Events*)self)->count; }
static Steinberg_tresult SC events_get(void* self, Steinberg_int32 k, struct Steinberg_Vst_Event* e) {
    Events* l = (Events*)self;
    if (k < 0 || k >= l->count) return Steinberg_kInvalidArgument;
    *e = l->all[k];
    return OK;
}
static Steinberg_tresult SC events_add(void* self, struct Steinberg_Vst_Event* e) { (void)self; (void)e; return OK; }
static Steinberg_Vst_IEventListVtbl g_events_calls = { none_query, stays, stays, events_count, events_get, events_add };

// --- What a CLAP plugin asks of us -------------------------------------------------------------------

static bool CLAP_ABI on_main(const clap_host_t* h) { (void)h; return !g_sounding; }
static bool CLAP_ABI on_audio(const clap_host_t* h) { (void)h; return g_sounding != 0; }
static const clap_host_thread_check_t g_threads = { on_main, on_audio };
static void CLAP_ABI knobs_changed(const clap_host_t* h, clap_param_rescan_flags f) { (void)f; ((Plug*)h->host_data)->dirty = 1; }
static void CLAP_ABI knobs_clear(const clap_host_t* h, clap_id id, clap_param_clear_flags f) { (void)h; (void)id; (void)f; }
static void CLAP_ABI knobs_flush(const clap_host_t* h) { ((Plug*)h->host_data)->dirty = 1; }
static const clap_host_params_t g_knobs_host = { knobs_changed, knobs_clear, knobs_flush };
static void CLAP_ABI state_dirty(const clap_host_t* h) { ((Plug*)h->host_data)->dirty = 1; }
static const clap_host_state_t g_state_host = { state_dirty };
static void CLAP_ABI latency_changed(const clap_host_t* h) { (void)h; }
static const clap_host_latency_t g_latency_host = { latency_changed };
static void CLAP_ABI log_line(const clap_host_t* h, clap_log_severity s, const char* m) { (void)h; (void)s; (void)m; }
static const clap_host_log_t g_log_host = { log_line };
static bool CLAP_ABI ports_ask(const clap_host_t* h, uint32_t f) { (void)h; (void)f; return false; }
static void CLAP_ABI ports_scan(const clap_host_t* h, uint32_t f) { (void)h; (void)f; }
static const clap_host_audio_ports_t g_ports_host = { ports_ask, ports_scan };
static uint32_t CLAP_ABI notes_kinds(const clap_host_t* h) { (void)h; return CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI; }
static const clap_host_note_ports_t g_notes_host = { notes_kinds, ports_scan };
static void CLAP_ABI gui_hints(const clap_host_t* h) { (void)h; }
static bool CLAP_ABI gui_size(const clap_host_t* h, uint32_t w, uint32_t t);
static bool CLAP_ABI gui_no(const clap_host_t* h) { (void)h; return false; }
static void CLAP_ABI gui_closed(const clap_host_t* h, bool gone) { (void)h; (void)gone; }
static const clap_host_gui_t g_gui_host = { gui_hints, gui_size, gui_no, gui_no, gui_closed };

static const void* CLAP_ABI host_part(const clap_host_t* h, const char* id) {
    (void)h;
    if (!strcmp(id, CLAP_EXT_THREAD_CHECK)) return &g_threads;
    if (!strcmp(id, CLAP_EXT_PARAMS)) return &g_knobs_host;
    if (!strcmp(id, CLAP_EXT_STATE)) return &g_state_host;
    if (!strcmp(id, CLAP_EXT_LATENCY)) return &g_latency_host;
    if (!strcmp(id, CLAP_EXT_LOG)) return &g_log_host;
    if (!strcmp(id, CLAP_EXT_AUDIO_PORTS)) return &g_ports_host;
    if (!strcmp(id, CLAP_EXT_NOTE_PORTS)) return &g_notes_host;
    if (!strcmp(id, CLAP_EXT_GUI)) return &g_gui_host;
    return NULL;
}
static void CLAP_ABI host_nothing(const clap_host_t* h) { (void)h; }
static void CLAP_ABI host_main(const clap_host_t* h) { ((Plug*)h->host_data)->wants_main = 1; }

// --- Files -------------------------------------------------------------------------------------------

#ifdef _WIN32
static HMODULE open_file(const char* path) {
    wchar_t w[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1024)) return NULL;
    // Plugins bring their own libraries, which lie beside them.
    HMODULE m = LoadLibraryExW(w, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!m) form(g_error, sizeof(g_error), "Плагин не открылся, ошибка Windows %lu", GetLastError());
    return m;
}
#define FIND(m, n) ((void*)GetProcAddress(m, n))
typedef HMODULE File;
static int is_folder(const char* path) {
    wchar_t w[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, 1024)) return 0;
    DWORD a = GetFileAttributesW(w);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
#define INSIDE "Contents\\x86_64-win"
#define SLASH "\\"
#define ENDING ".vst3"
#else
static void* open_file(const char* path) {
    void* m = dlopen(path, RTLD_LAZY | RTLD_LOCAL);
    if (!m) form(g_error, sizeof(g_error), "Плагин не открылся: %s", dlerror());
    return m;
}
#define FIND(m, n) dlsym(m, n)
typedef void* File;
static int is_folder(const char* path) { struct stat s; return !stat(path, &s) && S_ISDIR(s.st_mode); }
#ifdef __APPLE__
#define INSIDE "Contents/MacOS"
#define ENDING ""
#include <dirent.h>
// On a Mac every plugin is a folder, and its program may have any name.
static void program_of(const char* path, char* file, size_t cap) {
    char dir[1100];
    form(dir, sizeof(dir), "%s/Contents/MacOS", path);
    DIR* d = opendir(dir);
    for (struct dirent* e; d && (e = readdir(d));) if (e->d_name[0] != '.') { form(file, cap, "%s/%s", dir, e->d_name); break; }
    if (d) closedir(d);
}

// VST3 wants to know its own bundle.
static void* bundle_of(const char* path) {
    void* cf = dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation", RTLD_LAZY);
    if (!cf) return NULL;
    void* (*url)(void*, const uint8_t*, long, unsigned char) = (void* (*)(void*, const uint8_t*, long, unsigned char))dlsym(cf, "CFURLCreateFromFileSystemRepresentation");
    void* (*make)(void*, void*) = (void* (*)(void*, void*))dlsym(cf, "CFBundleCreate");
    void* u = url ? url(NULL, (const uint8_t*)path, (long)strlen(path), 1) : NULL;
    return u && make ? make(NULL, u) : NULL;
}
#else
#define INSIDE "Contents/x86_64-linux"
#define ENDING ".so"
#endif
#define SLASH "/"
#endif

static int ends(const char* s, const char* with) {
    size_t a = strlen(s), b = strlen(with);
    if (a < b) return 0;
    for (size_t k = 0; k < b; k++) { char c = s[a - b + k]; if (c >= 'A' && c <= 'Z') c += 32; if (c != with[k]) return 0; }
    return 1;
}

static Module* module(const char* given) {
    static char path[1024];
    form(path, sizeof(path), "%s", given);
#ifdef _WIN32
    for (char* c = path; *c; c++) if (*c == '/') *c = '\\';
#endif
    for (Module* m = g_modules; m; m = m->next) if (!strcmp(m->path, path)) return m;
#ifdef _WIN32
    static int ole;
    if (!ole) { ole = 1; OleInitialize(NULL); }
#endif
    Module* m = (Module*)calloc(1, sizeof(Module));
    if (!m) return NULL;
    form(m->path, sizeof(m->path), "%s", path);
    char file[1400];
    form(file, sizeof(file), "%s", path);
    if (ends(path, ".clap")) {
#ifdef __APPLE__
        if (is_folder(path)) program_of(path, file, sizeof(file));
#endif
        File f = open_file(file);
        const clap_plugin_entry_t* e = f ? (const clap_plugin_entry_t*)FIND(f, "clap_entry") : NULL;
        if (f && !e) say("Это не плагин CLAP");
        if (e && e->init(path)) m->clap = (const clap_plugin_factory_t*)e->get_factory(CLAP_PLUGIN_FACTORY_ID);
        if (!m->clap) { if (e) say("Плагин не запустился"); free(m); return NULL; }
    } else {
        if (is_folder(path)) {
            const char* name = path + strlen(path);
            while (name > path && name[-1] != '/' && name[-1] != '\\') name--;
            form(file, sizeof(file), "%s" SLASH INSIDE SLASH "%.*s" ENDING, path, (int)(strlen(name) - 5), name);
#ifdef __APPLE__
            program_of(path, file, sizeof(file));
#endif
        }
        File f = open_file(file);
        if (!f) { free(m); return NULL; }
#ifdef _WIN32
        int (*begin)(void) = (int (*)(void))FIND(f, "InitDll");
        int ready = !begin || (begin() & 255);
#elif defined(__APPLE__)
        int (*begin)(void*) = (int (*)(void*))FIND(f, "bundleEntry");
        int ready = !begin || (begin(bundle_of(path)) & 255);
#else
        int (*begin)(void*) = (int (*)(void*))FIND(f, "ModuleEntry");
        int ready = !begin || (begin(f) & 255);
#endif
        Steinberg_IPluginFactory* (SC* factory)(void) = (Steinberg_IPluginFactory* (SC*)(void))FIND(f, "GetPluginFactory");
        if (ready && factory) m->vst = factory();
        if (!m->vst) { say("Это не плагин VST3"); free(m); return NULL; }
        Steinberg_IPluginFactory3* third = NULL;
        if (V(m->vst)->queryInterface(m->vst, Steinberg_IPluginFactory3_iid, (void**)&third) == OK && third) {
            V(third)->setHostContext(third, (struct Steinberg_FUnknown*)&g_app);
            V(third)->release(third);
        }
    }
    m->next = g_modules;
    g_modules = m;
    return m;
}

typedef struct { char name[256], vendor[128]; int instrument; Steinberg_TUID id; const char* clap_id; } Kind;

static int has_word(const char* const* all, const char* w) {
    for (; all && *all; all++) if (!strcmp(*all, w)) return 1;
    return 0;
}

// The plugin number `want` of a file; answers 0 after the last one.
static int kind_at(Module* m, int want, Kind* out) {
    memset(out, 0, sizeof(*out));
    if (m->clap) {
        if ((uint32_t)want >= m->clap->get_plugin_count(m->clap)) return 0;
        const clap_plugin_descriptor_t* d = m->clap->get_plugin_descriptor(m->clap, (uint32_t)want);
        if (!d) return 0;
        form(out->name, sizeof(out->name), "%s", d->name ? d->name : d->id);
        form(out->vendor, sizeof(out->vendor), "%s", d->vendor ? d->vendor : "");
        out->instrument = has_word(d->features, CLAP_PLUGIN_FEATURE_INSTRUMENT);
        out->clap_id = d->id;
        return 1;
    }
    Steinberg_IPluginFactory2* two = NULL;
    V(m->vst)->queryInterface(m->vst, Steinberg_IPluginFactory2_iid, (void**)&two);
    int n = V(m->vst)->countClasses(m->vst), found = 0;
    for (int k = 0; k < n && !found; k++) {
        struct Steinberg_PClassInfo one;
        if (V(m->vst)->getClassInfo(m->vst, k, &one) != OK || strncmp(one.category, "Audio Module Class", 32) || want-- > 0) continue;
        form(out->name, sizeof(out->name), "%.64s", one.name);
        memcpy(out->id, one.cid, 16);
        struct Steinberg_PClassInfo2 more;
        if (two && V(two)->getClassInfo2(two, k, &more) == OK) {
            more.subCategories[127] = 0;
            out->instrument = strstr(more.subCategories, "Instrument") != NULL;
            form(out->vendor, sizeof(out->vendor), "%.64s", more.vendor);
        }
        found = 1;
    }
    if (two) V(two)->release(two);
    return found;
}

// Everything in a file, one in a line: "1 or 0 for instruments", name, author.
static int32_t do_kinds(const char* path, size_t len, uint8_t* out, int32_t cap) {
    char p[1024];
    if (len >= sizeof(p)) return -1;
    memcpy(p, path, len);
    p[len] = 0;
    g_error[0] = 0;
    Module* m = module(p);
    if (!m) return -1;
    Kind k;
    int32_t n = 0;
    for (int i = 0; kind_at(m, i, &k); i++) {
        char line[500];
        int l = form(line, sizeof(line), "%s%d\t%s\t%s", i ? "\n" : "", k.instrument, k.name, k.vendor);
        if (n + l > cap) break;
        memcpy(out + n, line, (size_t)l);
        n += l;
    }
    return n;
}

int32_t brack_error(uint8_t* out, int32_t cap) { return give(g_error, out, cap); }

// --- One plugin --------------------------------------------------------------------------------------

static void join_parts(Plug* p) {
    Steinberg_Vst_IConnectionPoint *a = NULL, *b = NULL;
    V(p->part)->queryInterface(p->part, Steinberg_Vst_IConnectionPoint_iid, (void**)&a);
    V(p->knobs)->queryInterface(p->knobs, Steinberg_Vst_IConnectionPoint_iid, (void**)&b);
    if (a && b) {
        V(a)->connect(a, b);
        V(b)->connect(b, a);
    }
    if (a) V(a)->release(a);
    if (b) V(b)->release(b);
}

static void tell_knobs(Plug* p) {
    Stream s = { &g_stream_calls, NULL, 0, 0, 0 };
    if (p->knobs && V(p->part)->getState(p->part, (struct Steinberg_IBStream*)&s) == OK) {
        s.at = 0;
        V(p->knobs)->setComponentState(p->knobs, (struct Steinberg_IBStream*)&s);
    }
    free(s.data);
}

static int open_vst(Plug* p, Module* m, Kind* k, int slot) {
    if (V(m->vst)->createInstance(m->vst, k->id, Steinberg_Vst_IComponent_iid, (void**)&p->part) != OK || !p->part) return 0;
    if (V(p->part)->initialize(p->part, (struct Steinberg_FUnknown*)&g_app) != OK) return 0;
    if (V(p->part)->queryInterface(p->part, Steinberg_Vst_IAudioProcessor_iid, (void**)&p->maker) != OK || !p->maker) return 0;
    if (V(p->part)->queryInterface(p->part, Steinberg_Vst_IEditController_iid, (void**)&p->knobs) != OK) p->knobs = NULL;
    if (!p->knobs) {
        Steinberg_TUID id;
        memset(id, 0, 16);
        if (V(p->part)->getControllerClassId(p->part, id) == OK && V(m->vst)->createInstance(m->vst, id, Steinberg_Vst_IEditController_iid, (void**)&p->knobs) == OK && p->knobs) {
            p->own_knobs = 1;
            V(p->knobs)->initialize(p->knobs, (struct Steinberg_FUnknown*)&g_app);
        } else p->knobs = NULL;
    }
    if (p->knobs) {
        g_handlers[slot].lpVtbl = &g_handler_calls;
        g_handlers[slot].plug = p;
        V(p->knobs)->setComponentHandler(p->knobs, (struct Steinberg_Vst_IComponentHandler*)&g_handlers[slot]);
        if (p->own_knobs) join_parts(p);
        tell_knobs(p);
    }
    return 1;
}

static int open_clap(Plug* p, Module* m, Kind* k) {
    clap_host_t h = { CLAP_VERSION_INIT, p, "Blood engine", "Blood", "", "1.0", host_part, host_nothing, host_nothing, host_main };
    p->host = h;
    p->clap = m->clap->create_plugin(m->clap, &p->host, k->clap_id);
    if (!p->clap) return 0;
    if (!p->clap->init(p->clap)) return 0;
    p->clap_knobs = (const clap_plugin_params_t*)p->clap->get_extension(p->clap, CLAP_EXT_PARAMS);
    p->clap_state = (const clap_plugin_state_t*)p->clap->get_extension(p->clap, CLAP_EXT_STATE);
    p->clap_view = (const clap_plugin_gui_t*)p->clap->get_extension(p->clap, CLAP_EXT_GUI);
    return 1;
}

void brack_hide(int32_t h);

static void do_close(int32_t h) {
    Plug* p = plug(h);
    if (!p) return;
    brack_hide(h);
    if (p->clap) p->clap->destroy(p->clap);
    if (p->knobs) {
        V(p->knobs)->setComponentHandler(p->knobs, NULL);
        if (p->own_knobs) V(p->knobs)->terminate(p->knobs);
        V(p->knobs)->release(p->knobs);
    }
    if (p->maker) V(p->maker)->release(p->maker);
    if (p->part) {
        V(p->part)->terminate(p->part);
        V(p->part)->release(p->part);
    }
    free(p->news);
    memset(p, 0, sizeof(*p));
}

// Answers the number of the plugin, or 0.
static int32_t do_open(const char* path, size_t len, int32_t which) {
    char name[1024];
    if (len >= sizeof(name)) return 0;
    memcpy(name, path, len);
    name[len] = 0;
    g_error[0] = 0;
    Module* m = module(name);
    if (!m) return 0;
    Kind k;
    if (!kind_at(m, which, &k)) { say("В файле нет такого плагина"); return 0; }
    int slot = 0;
    while (slot < MOST_PLUGS && g_plugs[slot].used) slot++;
    if (slot == MOST_PLUGS) { say("Открыто слишком много плагинов"); return 0; }
    Plug* p = &g_plugs[slot];
    memset(p, 0, sizeof(*p));
    p->used = 1;
    p->instrument = k.instrument;
    form(p->name, sizeof(p->name), "%s", k.name);
    if (!(m->clap ? open_clap(p, m, &k) : open_vst(p, m, &k, slot))) {
        // Half made is not safe to take apart.
        memset(p, 0, sizeof(*p));
        say("Плагин не запустился");
        return 0;
    }
    return slot + 1;
}

int32_t brack_instrument(int32_t h) { Plug* p = plug(h); return p && p->instrument; }

// 1 once after something has been turned in the window of the plugin.
int32_t brack_dirty(int32_t h) {
    Plug* p = plug(h);
    if (!p || !p->dirty) return 0;
    p->dirty = 0;
    return 1;
}

int32_t brack_knobs(int32_t h) {
    Plug* p = plug(h);
    if (!p) return 0;
    if (p->clap) return p->clap_knobs ? (int32_t)p->clap_knobs->count(p->clap) : 0;
    return p->knobs ? V(p->knobs)->getParameterCount(p->knobs) : 0;
}

// The name of a knob, a tab, and its value in words; empty when it is not for people. `now` is from 0 to 1.
static int32_t do_knob(int32_t h, int32_t k, float* now, int32_t* steps, uint8_t* out, int32_t cap) {
    Plug* p = plug(h);
    char line[600] = "", value[256] = "";
    *now = 0.0f;
    *steps = 0;
    if (!p) return 0;
    if (p->clap) {
        clap_param_info_t* i = (clap_param_info_t*)calloc(1, sizeof(clap_param_info_t));
        double v = 0.0;
        if (i && p->clap_knobs && p->clap_knobs->get_info(p->clap, (uint32_t)k, i) && !(i->flags & (CLAP_PARAM_IS_HIDDEN | CLAP_PARAM_IS_READONLY)) && i->max_value > i->min_value) {
            p->clap_knobs->get_value(p->clap, i->id, &v);
            p->clap_knobs->value_to_text(p->clap, i->id, v, value, sizeof(value));
            *now = (float)((v - i->min_value) / (i->max_value - i->min_value));
            if (i->flags & CLAP_PARAM_IS_STEPPED) *steps = (int32_t)(i->max_value - i->min_value);
            form(line, sizeof(line), "%s\t%s", i->name, value);
        }
        free(i);
        return give(line, out, cap);
    }
    struct Steinberg_Vst_ParameterInfo i;
    memset(&i, 0, sizeof(i));
    if (!p->knobs || V(p->knobs)->getParameterInfo(p->knobs, k, &i) != OK) return 0;
    // Read only, hidden, or a list of programs.
    if (i.flags & (Steinberg_Vst_ParameterInfo_ParameterFlags_kIsReadOnly | Steinberg_Vst_ParameterInfo_ParameterFlags_kIsHidden)) return 0;
    double v = V(p->knobs)->getParamNormalized(p->knobs, i.id);
    Steinberg_Vst_String128 s;
    memset(s, 0, sizeof(s));
    char title[300], units[100];
    narrow(i.title, title, sizeof(title));
    narrow(i.units, units, sizeof(units));
    // Hundreds of nameless knobs stand for the wheels of a MIDI keyboard.
    if (!title[0] || !strncmp(title, "MIDI CC ", 8)) return 0;
    if (V(p->knobs)->getParamStringByValue(p->knobs, i.id, v, s) == OK) narrow(s, value, sizeof(value));
    *now = (float)v;
    *steps = i.stepCount;
    form(line, sizeof(line), "%s\t%s %s", title, value, units);
    return give(line, out, cap);
}

static uint32_t CLAP_ABI in_size(const clap_input_events_t* l) { return ((uint32_t*)l->ctx)[0]; }
typedef struct { uint32_t count; clap_event_param_value_t one; } OneKnob;
static const clap_event_header_t* CLAP_ABI one_get(const clap_input_events_t* l, uint32_t k) { return k ? NULL : &((OneKnob*)l->ctx)->one.header; }
static bool CLAP_ABI out_push(const clap_output_events_t* l, const clap_event_header_t* e) { (void)l; (void)e; return true; }

static void do_turn(int32_t h, int32_t k, float v) {
    Plug* p = plug(h);
    if (!p) return;
    if (p->clap) {
        clap_param_info_t* i = (clap_param_info_t*)calloc(1, sizeof(clap_param_info_t));
        if (i && p->clap_knobs && p->clap_knobs->get_info(p->clap, (uint32_t)k, i)) {
            OneKnob o;
            memset(&o, 0, sizeof(o));
            o.count = 1;
            o.one.header.size = sizeof(o.one);
            o.one.header.type = CLAP_EVENT_PARAM_VALUE;
            o.one.param_id = i->id;
            o.one.cookie = i->cookie;
            o.one.note_id = o.one.port_index = o.one.channel = o.one.key = -1;
            o.one.value = i->min_value + (double)v * (i->max_value - i->min_value);
            if (i->flags & CLAP_PARAM_IS_STEPPED) o.one.value = (double)(int64_t)(o.one.value + (o.one.value < 0.0 ? -0.5 : 0.5));
            clap_input_events_t in = { &o, in_size, one_get };
            clap_output_events_t out = { NULL, out_push };
            p->clap_knobs->flush(p->clap, &in, &out);
            p->dirty = 1;
        }
        free(i);
        return;
    }
    struct Steinberg_Vst_ParameterInfo i;
    if (!p->knobs || V(p->knobs)->getParameterInfo(p->knobs, k, &i) != OK) return;
    if (i.stepCount > 0) v = (float)(int)(v * (float)i.stepCount + 0.5f) / (float)i.stepCount;
    V(p->knobs)->setParamNormalized(p->knobs, i.id, v);
    turned(p, i.id, v);
}

// --- Sound -------------------------------------------------------------------------------------------

// Notes are four numbers each: the frame, the key, 1 for down and 0 for up, and the strength to 127.
typedef struct { const int32_t* all; int count, next; int64_t from; } Notes;

static float *g_scratch[MOST_BUSES][MOST_CHANNELS];

static float** scratch(int bus) {
    for (int c = 0; c < MOST_CHANNELS; c++) if (!g_scratch[bus][c]) g_scratch[bus][c] = (float*)calloc(BLOCK, sizeof(float));
    return g_scratch[bus];
}

static int make_vst(Plug* p, const float* in, int64_t frames, Notes* notes, float* out, int64_t total, double tempo) {
    int ins = V(p->part)->getBusCount(p->part, 0, 0), outs = V(p->part)->getBusCount(p->part, 0, 1);
    if (outs < 1 || ins + outs > MOST_BUSES) { say("У плагина нет выхода звука"); return 0; }
    Steinberg_Vst_SpeakerArrangement want_in[MOST_BUSES], want_out[MOST_BUSES];
    for (int k = 0; k < MOST_BUSES; k++) want_in[k] = want_out[k] = 3; // left and right
    V(p->maker)->setBusArrangements(p->maker, ins ? want_in : NULL, ins, want_out, outs);
    struct Steinberg_Vst_AudioBusBuffers bi[MOST_BUSES], bo[MOST_BUSES];
    memset(bi, 0, sizeof(bi));
    memset(bo, 0, sizeof(bo));
    for (int k = 0; k < ins + outs; k++) {
        struct Steinberg_Vst_BusInfo info;
        memset(&info, 0, sizeof(info));
        int dir = k >= ins, at = dir ? k - ins : k;
        V(p->part)->getBusInfo(p->part, 0, dir, at, &info);
        V(p->part)->activateBus(p->part, 0, dir, at, at == 0);
        struct Steinberg_Vst_AudioBusBuffers* b = dir ? &bo[at] : &bi[at];
        b->numChannels = info.channelCount < MOST_CHANNELS ? info.channelCount : MOST_CHANNELS;
        b->Steinberg_Vst_AudioBusBuffers_channelBuffers32 = scratch(k);
    }
    for (int k = 0; k < V(p->part)->getBusCount(p->part, 1, 0); k++) V(p->part)->activateBus(p->part, 1, 0, k, 1);
    struct Steinberg_Vst_ProcessSetup setup = { Steinberg_Vst_ProcessModes_kOffline, Steinberg_Vst_SymbolicSampleSizes_kSample32, BLOCK, RATE };
    if (V(p->maker)->setupProcessing(p->maker, &setup) != OK) {
        setup.processMode = 0;
        V(p->maker)->setupProcessing(p->maker, &setup);
    }
    if (V(p->part)->setActive(p->part, 1) != OK) { say("Плагин не хочет работать"); return 0; }
    V(p->maker)->setProcessing(p->maker, 1);
    int64_t late = V(p->maker)->getLatencySamples(p->maker);
    if (late > 441000) late = 0;
    Queue* q = (Queue*)calloc((size_t)p->news_count + 1, sizeof(Queue));
    Changes turns = { &g_changes_calls, q, 0 }, heard = { &g_changes_calls, NULL, 0 };
    if (q) for (; turns.count < p->news_count; turns.count++) {
        q[turns.count].lpVtbl = &g_queue_calls;
        q[turns.count].id = p->news[turns.count].id;
        q[turns.count].v = p->news[turns.count].v;
    }
    p->news_count = 0;
    static Events events, back;
    events.lpVtbl = back.lpVtbl = &g_events_calls;
    back.count = 0;
    struct Steinberg_Vst_ProcessContext now;
    memset(&now, 0, sizeof(now));
    now.sampleRate = RATE;
    now.tempo = tempo;
    now.timeSigNumerator = now.timeSigDenominator = 4;
    now.state = 2 | 1 << 9 | 1 << 10 | 1 << 11 | 1 << 13; // playing; the place in music, bars, tempo and beats are known
    int fine = 1;
    for (int64_t at = 0; at < total + late && fine; at += BLOCK) {
        for (int c = 0; ins && c < bi[0].numChannels; c++) {
            float* to = bi[0].Steinberg_Vst_AudioBusBuffers_channelBuffers32[c];
            for (int i = 0; i < BLOCK; i++) to[i] = in && at + i < frames ? (bi[0].numChannels == 1 ? (in[(at + i) * 2] + in[(at + i) * 2 + 1]) * 0.5f : c < 2 ? in[(at + i) * 2 + c] : 0.0f) : 0.0f;
        }
        for (int k = 1; k < ins; k++) for (int c = 0; c < bi[k].numChannels; c++) memset(bi[k].Steinberg_Vst_AudioBusBuffers_channelBuffers32[c], 0, BLOCK * sizeof(float));
        for (int k = 0; k < outs; k++) for (int c = 0; c < bo[k].numChannels; c++) memset(bo[k].Steinberg_Vst_AudioBusBuffers_channelBuffers32[c], 0, BLOCK * sizeof(float));
        events.count = 0;
        while (notes->next < notes->count && notes->all[notes->next * 4] < at + BLOCK && events.count < 256) {
            const int32_t* n = &notes->all[notes->next++ * 4];
            struct Steinberg_Vst_Event* e = &events.all[events.count++];
            memset(e, 0, sizeof(*e));
            e->sampleOffset = n[0] < at ? 0 : (int32_t)(n[0] - at);
            if (n[2]) {
                e->type = 0;
                e->Steinberg_Vst_Event_noteOn.pitch = (int16_t)n[1];
                e->Steinberg_Vst_Event_noteOn.velocity = (float)n[3] / 127.0f;
                e->Steinberg_Vst_Event_noteOn.noteId = -1;
            } else {
                e->type = 1;
                e->Steinberg_Vst_Event_noteOff.pitch = (int16_t)n[1];
                e->Steinberg_Vst_Event_noteOff.noteId = -1;
            }
        }
        now.projectTimeSamples = now.continousTimeSamples = at;
        now.projectTimeMusic = (double)at / RATE * tempo / 60.0;
        now.barPositionMusic = (double)((int64_t)(now.projectTimeMusic / 4.0)) * 4.0;
        struct Steinberg_Vst_ProcessData d;
        memset(&d, 0, sizeof(d));
        d.processMode = setup.processMode;
        d.numSamples = BLOCK;
        d.numInputs = ins;
        d.numOutputs = outs;
        d.inputs = ins ? bi : NULL;
        d.outputs = bo;
        d.inputParameterChanges = (struct Steinberg_Vst_IParameterChanges*)&turns;
        d.outputParameterChanges = (struct Steinberg_Vst_IParameterChanges*)&heard;
        d.inputEvents = (struct Steinberg_Vst_IEventList*)&events;
        d.outputEvents = (struct Steinberg_Vst_IEventList*)&back;
        d.processContext = &now;
        fine = V(p->maker)->process(p->maker, &d) == OK;
        turns.count = 0;
        float** b = bo[0].Steinberg_Vst_AudioBusBuffers_channelBuffers32;
        for (int i = 0; i < BLOCK && bo[0].numChannels > 0; i++) {
            int64_t to = at + i - late;
            if (to < 0 || to >= total) continue;
            out[to * 2] = b[0][i];
            out[to * 2 + 1] = b[bo[0].numChannels > 1 ? 1 : 0][i];
        }
    }
    V(p->maker)->setProcessing(p->maker, 0);
    V(p->part)->setActive(p->part, 0);
    free(q);
    if (!fine) say("Плагин остановился с ошибкой");
    return fine;
}

typedef struct { uint32_t count; union { clap_event_note_t note; clap_event_midi_t midi; } all[256]; } ClapEvents;
static const clap_event_header_t* CLAP_ABI notes_get(const clap_input_events_t* l, uint32_t k) {
    ClapEvents* e = (ClapEvents*)l->ctx;
    return k < e->count ? &e->all[k].note.header : NULL;
}

static int make_clap(Plug* p, const float* in, int64_t frames, Notes* notes, float* out, int64_t total, double tempo) {
    const clap_plugin_audio_ports_t* ports = (const clap_plugin_audio_ports_t*)p->clap->get_extension(p->clap, CLAP_EXT_AUDIO_PORTS);
    const clap_plugin_note_ports_t* keys = (const clap_plugin_note_ports_t*)p->clap->get_extension(p->clap, CLAP_EXT_NOTE_PORTS);
    const clap_plugin_latency_t* wait = (const clap_plugin_latency_t*)p->clap->get_extension(p->clap, CLAP_EXT_LATENCY);
    const clap_plugin_render_t* way = (const clap_plugin_render_t*)p->clap->get_extension(p->clap, CLAP_EXT_RENDER);
    int ins = ports ? (int)ports->count(p->clap, true) : 0, outs = ports ? (int)ports->count(p->clap, false) : 0;
    if (outs < 1 || ins + outs > MOST_BUSES) { say("У плагина нет выхода звука"); return 0; }
    clap_audio_buffer_t bi[MOST_BUSES], bo[MOST_BUSES];
    memset(bi, 0, sizeof(bi));
    memset(bo, 0, sizeof(bo));
    clap_audio_port_info_t* info = (clap_audio_port_info_t*)calloc(1, sizeof(clap_audio_port_info_t));
    if (!info) return 0;
    for (int k = 0; k < ins + outs; k++) {
        int dir = k >= ins, at = dir ? k - ins : k;
        ports->get(p->clap, (uint32_t)at, !dir, info);
        clap_audio_buffer_t* b = dir ? &bo[at] : &bi[at];
        b->channel_count = info->channel_count < MOST_CHANNELS ? info->channel_count : MOST_CHANNELS;
        b->data32 = scratch(k);
    }
    free(info);
    int midi = 0;
    if (keys && keys->count(p->clap, true)) {
        clap_note_port_info_t n;
        memset(&n, 0, sizeof(n));
        if (keys->get(p->clap, 0, true, &n)) midi = !(n.supported_dialects & CLAP_NOTE_DIALECT_CLAP);
    }
    if (way && way->set) way->set(p->clap, CLAP_RENDER_OFFLINE);
    if (!p->clap->activate(p->clap, RATE, 1, BLOCK)) { say("Плагин не хочет работать"); return 0; }
    int64_t late = wait ? wait->get(p->clap) : 0;
    if (late > 441000) late = 0;
    g_sounding = 1;
    int fine = p->clap->start_processing(p->clap);
    static ClapEvents events;
    clap_input_events_t list = { &events, in_size, notes_get };
    clap_output_events_t back = { NULL, out_push };
    clap_event_transport_t now;
    memset(&now, 0, sizeof(now));
    now.header.size = sizeof(now);
    now.header.type = CLAP_EVENT_TRANSPORT;
    now.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_HAS_SECONDS_TIMELINE | CLAP_TRANSPORT_HAS_TIME_SIGNATURE | CLAP_TRANSPORT_IS_PLAYING;
    now.tempo = tempo;
    now.tsig_num = now.tsig_denom = 4;
    for (int64_t at = 0; at < total + late && fine; at += BLOCK) {
        for (uint32_t c = 0; ins && c < bi[0].channel_count; c++)
            for (int i = 0; i < BLOCK; i++) bi[0].data32[c][i] = in && at + i < frames ? (bi[0].channel_count == 1 ? (in[(at + i) * 2] + in[(at + i) * 2 + 1]) * 0.5f : c < 2 ? in[(at + i) * 2 + c] : 0.0f) : 0.0f;
        for (int k = 1; k < ins; k++) for (uint32_t c = 0; c < bi[k].channel_count; c++) memset(bi[k].data32[c], 0, BLOCK * sizeof(float));
        for (int k = 0; k < outs; k++) for (uint32_t c = 0; c < bo[k].channel_count; c++) memset(bo[k].data32[c], 0, BLOCK * sizeof(float));
        events.count = 0;
        while (notes->next < notes->count && notes->all[notes->next * 4] < at + BLOCK && events.count < 256) {
            const int32_t* n = &notes->all[notes->next++ * 4];
            uint32_t time = n[0] < at ? 0 : (uint32_t)(n[0] - at);
            memset(&events.all[events.count], 0, sizeof(events.all[0]));
            if (midi) {
                clap_event_midi_t* e = &events.all[events.count++].midi;
                e->header.size = sizeof(*e);
                e->header.type = CLAP_EVENT_MIDI;
                e->header.time = time;
                e->data[0] = n[2] ? 0x90 : 0x80;
                e->data[1] = (uint8_t)n[1];
                e->data[2] = (uint8_t)n[3];
            } else {
                clap_event_note_t* e = &events.all[events.count++].note;
                e->header.size = sizeof(*e);
                e->header.type = n[2] ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF;
                e->header.time = time;
                e->note_id = -1;
                e->key = (int16_t)n[1];
                e->velocity = (double)n[3] / 127.0;
            }
        }
        double seconds = (double)at / RATE, beats = seconds * tempo / 60.0;
        now.song_pos_seconds = (clap_sectime)(seconds * (double)CLAP_SECTIME_FACTOR);
        now.song_pos_beats = (clap_beattime)(beats * (double)CLAP_BEATTIME_FACTOR);
        now.bar_number = (int32_t)(beats / 4.0);
        now.bar_start = (clap_beattime)((double)now.bar_number * 4.0 * (double)CLAP_BEATTIME_FACTOR);
        clap_process_t d = { at, BLOCK, &now, ins ? bi : NULL, bo, (uint32_t)ins, (uint32_t)outs, &list, &back };
        fine = p->clap->process(p->clap, &d) != CLAP_PROCESS_ERROR;
        for (int i = 0; i < BLOCK && bo[0].channel_count > 0; i++) {
            int64_t to = at + i - late;
            if (to < 0 || to >= total) continue;
            out[to * 2] = bo[0].data32[0][i];
            out[to * 2 + 1] = bo[0].data32[bo[0].channel_count > 1 ? 1 : 0][i];
        }
    }
    p->clap->stop_processing(p->clap);
    g_sounding = 0;
    p->clap->deactivate(p->clap);
    if (!fine) say("Плагин остановился с ошибкой");
    return fine;
}

// Makes `out_len / 2` frames of stereo from the frames given and the notes. Answers 1, or 0 with an error.
static int32_t do_make(int32_t h, const float* in, size_t in_len, const int32_t* notes, size_t notes_len, float* out, size_t out_len, float tempo) {
    Plug* p = plug(h);
    g_error[0] = 0;
    if (!p) { say("Плагин не открыт"); return 0; }
    Notes n = { notes, (int)(notes_len / 4), 0, 0 };
    memset(out, 0, out_len * sizeof(float));
    int fine = p->clap ? make_clap(p, in_len ? in : NULL, (int64_t)in_len / 2, &n, out, (int64_t)out_len / 2, tempo) : make_vst(p, in_len ? in : NULL, (int64_t)in_len / 2, &n, out, (int64_t)out_len / 2, tempo);
    // A broken plugin must not break the ears.
    for (size_t k = 0; k < out_len; k++) if (!(out[k] > -8.0f && out[k] < 8.0f)) out[k] = 0.0f;
    return fine;
}

// --- Keeping what was turned -------------------------------------------------------------------------

static int64_t CLAP_ABI clap_write(const clap_ostream_t* o, const void* d, uint64_t n) {
    Steinberg_int32 did = 0;
    if (n > 1 << 24) n = 1 << 24;
    return stream_write(o->ctx, (void*)d, (Steinberg_int32)n, &did) == OK ? did : -1;
}
static int64_t CLAP_ABI clap_read(const clap_istream_t* i, void* d, uint64_t n) {
    Steinberg_int32 did = 0;
    if (n > 1 << 24) n = 1 << 24;
    stream_read(i->ctx, d, (Steinberg_int32)n, &did);
    return did;
}

static Stream g_kept;

// Writes the state down and answers its size; brack_state_take copies it.
static uint64_t do_state(int32_t h) {
    Plug* p = plug(h);
    free(g_kept.data);
    memset(&g_kept, 0, sizeof(g_kept));
    g_kept.lpVtbl = &g_stream_calls;
    if (!p) return 0;
    if (p->clap) {
        clap_ostream_t o = { &g_kept, clap_write };
        if (!p->clap_state || !p->clap_state->save(p->clap, &o)) g_kept.size = 0;
        return (uint64_t)g_kept.size;
    }
    if (p->news_count) {
        // The part that sounds learns of the knobs only while it works.
        float quiet[BLOCK * 2];
        Notes none = { NULL, 0, 0, 0 };
        make_vst(p, NULL, 0, &none, quiet, BLOCK, 120.0);
    }
    uint32_t zero = 0;
    stream_write(&g_kept, &zero, 4, NULL);
    V(p->part)->getState(p->part, (struct Steinberg_IBStream*)&g_kept);
    uint32_t first = (uint32_t)(g_kept.size - 4);
    g_kept.at = g_kept.size;
    if (p->knobs && p->own_knobs) {
        Stream s = { &g_stream_calls, NULL, 0, 0, 0 };
        if (V(p->knobs)->getState(p->knobs, (struct Steinberg_IBStream*)&s) == OK && s.size) stream_write(&g_kept, s.data, (Steinberg_int32)s.size, NULL);
        free(s.data);
    }
    memcpy(g_kept.data, &first, 4);
    return (uint64_t)g_kept.size;
}

void brack_state_take(uint8_t* out, size_t cap) { memcpy(out, g_kept.data, cap < (size_t)g_kept.size ? cap : (size_t)g_kept.size); }

static int32_t do_restore(int32_t h, const uint8_t* data, size_t len) {
    Plug* p = plug(h);
    if (!p || !len) return 0;
    if (p->clap) {
        Stream s = { &g_stream_calls, (uint8_t*)data, (int64_t)len, (int64_t)len, 0 };
        clap_istream_t i = { &s, clap_read };
        return p->clap_state && p->clap_state->load(p->clap, &i);
    }
    uint32_t first = 0;
    if (len < 4) return 0;
    memcpy(&first, data, 4);
    if (first > len - 4) return 0;
    Stream s = { &g_stream_calls, (uint8_t*)data + 4, first, first, 0 };
    int fine = V(p->part)->setState(p->part, (struct Steinberg_IBStream*)&s) == OK;
    if (p->knobs) {
        s.at = 0;
        V(p->knobs)->setComponentState(p->knobs, (struct Steinberg_IBStream*)&s);
        Stream t = { &g_stream_calls, (uint8_t*)data + 4 + first, (int64_t)(len - 4 - first), (int64_t)(len - 4 - first), 0 };
        if (t.size) V(p->knobs)->setState(p->knobs, (struct Steinberg_IBStream*)&t);
    }
    p->news_count = 0;
    p->dirty = 0;
    return fine;
}

// --- The window of a plugin --------------------------------------------------------------------------

// Once in a frame.
static void do_tick(void) {
    for (int k = 0; k < MOST_PLUGS; k++) {
        Plug* p = &g_plugs[k];
        if (!p->used || !p->clap || !p->wants_main) continue;
        p->wants_main = 0;
        p->clap->on_main_thread(p->clap);
    }
}

#ifdef _WIN32

static void fit(HWND w, int wide, int high) {
    RECT r = { 0, 0, wide, high };
    AdjustWindowRectEx(&r, (DWORD)GetWindowLongPtrW(w, GWL_STYLE), FALSE, (DWORD)GetWindowLongPtrW(w, GWL_EXSTYLE));
    SetWindowPos(w, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static bool CLAP_ABI gui_size(const clap_host_t* h, uint32_t w, uint32_t t) {
    Plug* p = (Plug*)h->host_data;
    if (p->window) fit(p->window, (int)w, (int)t);
    return p->window != NULL;
}

static Steinberg_tresult SC frame_query(void* self, const Steinberg_TUID iid, void** obj) {
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_IPlugFrame_iid)) { *obj = self; return OK; }
    *obj = NULL;
    return Steinberg_kNoInterface;
}
static Steinberg_tresult SC frame_resize(void* self, struct Steinberg_IPlugView* view, struct Steinberg_ViewRect* r) {
    (void)self;
    for (int k = 0; k < MOST_PLUGS; k++) {
        if (!g_plugs[k].used || g_plugs[k].view != (Steinberg_IPlugView*)view || !g_plugs[k].window) continue;
        fit(g_plugs[k].window, r->right - r->left, r->bottom - r->top);
        V(g_plugs[k].view)->onSize(g_plugs[k].view, r);
        return OK;
    }
    return Steinberg_kResultFalse;
}
static Steinberg_IPlugFrameVtbl g_frame_calls = { frame_query, stays, stays, frame_resize };
static Steinberg_IPlugFrame g_frame = { &g_frame_calls };

static LRESULT CALLBACK window_call(HWND w, UINT m, WPARAM a, LPARAM b) {
    int32_t h = (int32_t)GetWindowLongPtrW(w, GWLP_USERDATA);
    Plug* p = plug(h);
    if (m == WM_CLOSE) { brack_hide(h); return 0; }
    if (m == WM_SIZE && p && a != SIZE_MINIMIZED) {
        int wide = LOWORD(b), high = HIWORD(b);
        if (p->view && V(p->view)->canResize(p->view) == OK) {
            struct Steinberg_ViewRect r = { 0, 0, wide, high };
            V(p->view)->onSize(p->view, &r);
        } else if (p->clap && p->clap_view && p->clap_view->can_resize(p->clap)) {
            uint32_t cw = (uint32_t)wide, ch = (uint32_t)high;
            if (p->clap_view->adjust_size(p->clap, &cw, &ch)) p->clap_view->set_size(p->clap, cw, ch);
        }
    }
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(w, m, a, b);
}

int32_t brack_shown(int32_t h) { Plug* p = plug(h); return p && p->window; }

void brack_hide(int32_t h) {
    Plug* p = plug(h);
    if (!p || !p->window) return;
    HWND w = p->window;
    if (p->view) {
        V(p->view)->setFrame(p->view, NULL);
        V(p->view)->removed(p->view);
        V(p->view)->release(p->view);
        p->view = NULL;
    }
    if (p->clap && p->clap_view) p->clap_view->destroy(p->clap);
    p->window = NULL;
    p->dirty = 1;
    DestroyWindow(w);
}

// Opens the plugin's own window; answers 0 when it has none.
static int32_t do_show(int32_t h) {
    Plug* p = plug(h);
    g_error[0] = 0;
    if (!p) return 0;
    if (p->window) { SetForegroundWindow(p->window); return 1; }
    static int known;
    if (!known) {
        WNDCLASSEXW c;
        memset(&c, 0, sizeof(c));
        c.cbSize = sizeof(c);
        c.lpfnWndProc = window_call;
        c.hInstance = GetModuleHandleW(NULL);
        c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        c.hbrBackground = (HBRUSH)(COLOR_WINDOWTEXT + 1);
        c.lpszClassName = L"BloodPlugin";
        known = RegisterClassExW(&c) != 0;
    }
    int wide = 600, high = 400, grows = 0;
    if (!p->clap) {
        p->view = p->knobs ? (Steinberg_IPlugView*)V(p->knobs)->createView(p->knobs, "editor") : NULL;
        if (!p->view) return 0;
        if (V(p->view)->isPlatformTypeSupported(p->view, "HWND") != OK) { V(p->view)->release(p->view); p->view = NULL; return 0; }
        V(p->view)->setFrame(p->view, (struct Steinberg_IPlugFrame*)&g_frame);
        struct Steinberg_ViewRect r = { 0, 0, 0, 0 };
        if (V(p->view)->getSize(p->view, &r) == OK && r.right > r.left) { wide = r.right - r.left; high = r.bottom - r.top; }
        grows = V(p->view)->canResize(p->view) == OK;
    } else {
        if (!p->clap_view || !p->clap_view->is_api_supported(p->clap, CLAP_WINDOW_API_WIN32, false) || !p->clap_view->create(p->clap, CLAP_WINDOW_API_WIN32, false)) return 0;
        uint32_t cw = 0, ch = 0;
        if (p->clap_view->get_size(p->clap, &cw, &ch) && cw && ch) { wide = (int)cw; high = (int)ch; }
        grows = p->clap_view->can_resize(p->clap);
    }
    wchar_t title[256];
    MultiByteToWideChar(CP_UTF8, 0, p->name, -1, title, 256);
    title[255] = 0;
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN | (grows ? WS_THICKFRAME | WS_MAXIMIZEBOX : 0);
    // Above the editor, but not above other programs.
    HWND w = CreateWindowExW(0, L"BloodPlugin", title, style, CW_USEDEFAULT, CW_USEDEFAULT, wide, high, GetActiveWindow(), NULL, GetModuleHandleW(NULL), NULL);
    if (!w) return 0;
    fit(w, wide, high);
    p->window = w;
    int fine;
    if (p->view) {
        Steinberg_IPlugViewContentScaleSupport* s = NULL;
        UINT (WINAPI* dpi)(HWND) = (UINT (WINAPI*)(HWND))(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
        if (dpi && V(p->view)->queryInterface(p->view, Steinberg_IPlugViewContentScaleSupport_iid, (void**)&s) == OK && s) {
            V(s)->setContentScaleFactor(s, (float)dpi(w) / 96.0f);
            V(s)->release(s);
        }
        fine = V(p->view)->attached(p->view, w, "HWND") == OK;
        struct Steinberg_ViewRect r = { 0, 0, 0, 0 };
        if (fine && V(p->view)->getSize(p->view, &r) == OK && r.right > r.left) fit(w, r.right - r.left, r.bottom - r.top);
    } else {
        clap_window_t at;
        at.api = CLAP_WINDOW_API_WIN32;
        at.win32 = w;
        fine = p->clap_view->set_parent(p->clap, &at) && p->clap_view->show(p->clap);
    }
    SetWindowLongPtrW(w, GWLP_USERDATA, h);
    if (!fine) { brack_hide(h); return 0; }
    ShowWindow(w, SW_SHOW);
    return 1;
}

// Folders where plugins are put, one in a line.
int32_t brack_places(uint8_t* out, int32_t cap) {
    const wchar_t* roots[4][2] = { { L"CommonProgramFiles", L"\\VST3" }, { L"CommonProgramFiles", L"\\CLAP" }, { L"LOCALAPPDATA", L"\\Programs\\Common\\VST3" }, { L"LOCALAPPDATA", L"\\Programs\\Common\\CLAP" } };
    int32_t n = 0;
    for (int k = 0; k < 4; k++) {
        wchar_t w[1024];
        DWORD l = GetEnvironmentVariableW(roots[k][0], w, 900);
        if (!l || l >= 900) continue;
        wcscat(w, roots[k][1]);
        char line[2048];
        int m = WideCharToMultiByte(CP_UTF8, 0, w, -1, line, sizeof(line), NULL, NULL) - 1;
        if (m <= 0 || n + m + 1 > cap) continue;
        if (n) out[n++] = '\n';
        memcpy(out + n, line, (size_t)m);
        n += m;
    }
    return n;
}

#else

static bool CLAP_ABI gui_size(const clap_host_t* h, uint32_t w, uint32_t t) { (void)h; (void)w; (void)t; return false; }
int32_t brack_shown(int32_t h) { (void)h; return 0; }
void brack_hide(int32_t h) { (void)h; }
static int32_t do_show(int32_t h) { (void)h; return 0; }
#ifdef __APPLE__
int32_t brack_places(uint8_t* out, int32_t cap) {
    char all[2600];
    const char* home = getenv("HOME");
    form(all, sizeof(all), "/Library/Audio/Plug-Ins/VST3\n/Library/Audio/Plug-Ins/CLAP\n%s/Library/Audio/Plug-Ins/VST3\n%s/Library/Audio/Plug-Ins/CLAP", home ? home : "", home ? home : "");
    return give(all, out, cap);
}
#else
int32_t brack_places(uint8_t* out, int32_t cap) { return give("/usr/lib/vst3\n/usr/lib/clap\n/usr/local/lib/vst3\n/usr/local/lib/clap", out, cap); }
#endif

#endif

// --- What the editor calls: the work above, and then home ----------------------------------------------

int32_t brack_kinds(const char* path, size_t len, uint8_t* out, int32_t cap) { int32_t v = do_kinds(path, len, out, cap); back(); return v; }
int32_t brack_open(const char* path, size_t len, int32_t which) { int32_t v = do_open(path, len, which); back(); return v; }
void brack_close(int32_t h) { do_close(h); back(); }
int32_t brack_knob(int32_t h, int32_t k, float* now, int32_t* steps, uint8_t* out, int32_t cap) { int32_t v = do_knob(h, k, now, steps, out, cap); back(); return v; }
void brack_turn(int32_t h, int32_t k, float v) { do_turn(h, k, v); back(); }
int32_t brack_make(int32_t h, const float* in, size_t in_len, const int32_t* notes, size_t notes_len, float* out, size_t out_len, float tempo) { int32_t v = do_make(h, in, in_len, notes, notes_len, out, out_len, tempo); back(); return v; }
uint64_t brack_state(int32_t h) { uint64_t v = do_state(h); back(); return v; }
int32_t brack_restore(int32_t h, const uint8_t* data, size_t len) { int32_t v = do_restore(h, data, len); back(); return v; }
void brack_tick(void) { do_tick(); back(); }
int32_t brack_show(int32_t h) { int32_t v = do_show(h); back(); return v; }
