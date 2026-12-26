// Sockets for games: whole messages over TCP that never block the frame, and a shout into the
// local network to find who plays there.
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
typedef SOCKET Sock;
#define BAD INVALID_SOCKET
#define last_error() WSAGetLastError()
#define would_wait(e) ((e) == WSAEWOULDBLOCK || (e) == WSAEINPROGRESS)
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Sock;
#define BAD (-1)
#define closesocket close
#define last_error() errno
#define would_wait(e) ((e) == EWOULDBLOCK || (e) == EAGAIN || (e) == EINPROGRESS)
#endif
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MOST_PEERS 104
#define MOST_MESSAGE (1 << 20)
#define MOST_WAITING (8 << 20)

typedef struct {
    Sock s;
    int used, connecting, told;
    int wait_ms;
    uint8_t* in;
    size_t in_len, in_cap;
    uint8_t* out;
    size_t out_len, out_cap;
    // Quick messages go as single packets: this word says whose they are.
    uint8_t word[8];
    int has_word, open;
    struct sockaddr_in way;
    uint64_t knocked;
} Peer;

typedef struct Event {
    struct Event* next;
    int kind, from;
    size_t len;
    uint8_t data[];
} Event;

static Peer peers[MOST_PEERS];
static Sock listener = BAD;
static Sock ear = BAD;    // hears questions and answers of the local network
static char title[200];   // what the host answers; empty when it hides
static int title_port;
static int started;

static uint64_t now_ms(void) {
#ifdef _WIN32
    return GetTickCount64();
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
#endif
}
static Event *first, *last;

// "a", "b" and "c" one after another; answers the length, or 0 when there is no room.
static int join(char* out, int cap, const char* a, const char* b, const char* c) {
    int n = (int)(strlen(a) + strlen(b) + strlen(c));
    if (n >= cap) return 0;
    strcpy(out, a);
    strcat(out, b);
    strcat(out, c);
    return n;
}

static void tell(int kind, int from, const void* data, size_t len) {
    Event* e = (Event*)malloc(sizeof(Event) + len + 1);
    if (!e) return;
    e->next = NULL;
    e->kind = kind;
    e->from = from;
    e->len = len;
    if (len) memcpy(e->data, data, len);
    if (last) last->next = e; else first = e;
    last = e;
}

static void quiet(Sock s) {
#ifdef _WIN32
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
}

static void hurry(Sock s) {
    int on = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&on, sizeof(on));
}

static int start(void) {
    if (started) return 1;
#ifdef _WIN32
    WSADATA d;
    if (WSAStartup(MAKEWORD(2, 2), &d)) return 0;
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    started = 1;
    return 1;
}

static void drop(int i, int say) {
    Peer* p = &peers[i];
    if (!p->used) return;
    closesocket(p->s);
    free(p->in);
    free(p->out);
    int told = p->told;
    memset(p, 0, sizeof(*p));
    if (say) tell(told ? 2 : 4, i + 1, NULL, 0);
}

static int add_peer(Sock s, int connecting) {
    for (int i = 0; i < MOST_PEERS; i++) {
        if (peers[i].used) continue;
        memset(&peers[i], 0, sizeof(Peer));
        peers[i].used = 1;
        peers[i].s = s;
        peers[i].connecting = connecting;
        quiet(s);
        hurry(s);
        return i;
    }
    closesocket(s);
    return -1;
}

static int grow(uint8_t** b, size_t* cap, size_t need) {
    if (need <= *cap) return 1;
    size_t n = *cap ? *cap : 4096;
    while (n < need) n *= 2;
    uint8_t* q = (uint8_t*)realloc(*b, n);
    if (!q) return 0;
    *b = q;
    *cap = n;
    return 1;
}

static void push_out(int i) {
    Peer* p = &peers[i];
    while (p->used && p->out_len > 0) {
        int n = (int)send(p->s, (const char*)p->out, (int)(p->out_len > 65536 ? 65536 : p->out_len), 0);
        if (n > 0) {
            memmove(p->out, p->out + n, p->out_len - (size_t)n);
            p->out_len -= (size_t)n;
        } else {
            if (n < 0 && would_wait(last_error())) return;
            drop(i, 1);
            return;
        }
    }
}

static void pull_in(int i) {
    Peer* p = &peers[i];
    for (int turn = 0; turn < 64 && p->used; turn++) {
        if (!grow(&p->in, &p->in_cap, p->in_len + 65536)) {
            drop(i, 1);
            return;
        }
        int n = (int)recv(p->s, (char*)p->in + p->in_len, 65536, 0);
        if (n == 0 || (n < 0 && !would_wait(last_error()))) {
            drop(i, 1);
            return;
        }
        if (n < 0) return;
        p->in_len += (size_t)n;
        size_t at = 0;
        while (p->in_len - at >= 4) {
            const uint8_t* h = p->in + at;
            size_t len = (size_t)h[0] | (size_t)h[1] << 8 | (size_t)h[2] << 16 | (size_t)h[3] << 24;
            if (len > MOST_MESSAGE) {
                drop(i, 1);
                return;
            }
            if (p->in_len - at - 4 < len) break;
            tell(3, i + 1, p->in + at + 4, len);
            at += 4 + len;
        }
        if (at) {
            memmove(p->in, p->in + at, p->in_len - at);
            p->in_len -= at;
        }
    }
}

static int open_ear(int port) {
    if (ear != BAD) return 1;
    ear = socket(AF_INET, SOCK_DGRAM, 0);
    if (ear == BAD) return 0;
    int on = 1;
    setsockopt(ear, SOL_SOCKET, SO_BROADCAST, (const char*)&on, sizeof(on));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons((uint16_t)port);
    if (port) {
        setsockopt(ear, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof(on));
    }
    if (bind(ear, (struct sockaddr*)&a, sizeof(a))) {
        closesocket(ear);
        ear = BAD;
        return 0;
    }
    quiet(ear);
    return 1;
}

static void close_ear(void) {
    if (ear != BAD) closesocket(ear);
    ear = BAD;
}

void bnet_close(void) {
    for (int i = 0; i < MOST_PEERS; i++) {
        if (peers[i].used && !peers[i].connecting) push_out(i);
        drop(i, 0);
    }
    if (listener != BAD) closesocket(listener);
    listener = BAD;
    close_ear();
    title[0] = 0;
    while (first) {
        Event* e = first;
        first = e->next;
        free(e);
    }
    last = NULL;
}

// Waits for players. Answers 0, or the number of the error.
int32_t bnet_host(int32_t port) {
    if (!start()) return 1;
    bnet_close();
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == BAD) return last_error();
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons((uint16_t)port);
#ifndef _WIN32
    int on = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof(on));
#endif
    if (bind(listener, (struct sockaddr*)&a, sizeof(a)) || listen(listener, 16)) {
        int e = last_error();
        closesocket(listener);
        listener = BAD;
        return e ? e : 1;
    }
    quiet(listener);
    title_port = port;
    open_ear(port);
    return 0;
}

// Starts to connect; event 1 or 4 tells how it went.
int32_t bnet_join(const char* address, size_t len, int32_t port) {
    if (!start()) return 1;
    bnet_close();
    char name[256], number[16];
    if (len == 0 || len > 250 || port < 1) return 2;
    memcpy(name, address, len);
    name[len] = 0;
    int digits = 0, rest = port;
    char back[16];
    do back[digits++] = (char)('0' + rest % 10); while ((rest /= 10) > 0);
    for (int k = 0; k < digits; k++) number[k] = back[digits - 1 - k];
    number[digits] = 0;
    struct addrinfo hint, *found = NULL;
    memset(&hint, 0, sizeof(hint));
    hint.ai_family = AF_INET;
    hint.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(name, number, &hint, &found) || !found) return 3;
    Sock s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == BAD) {
        freeaddrinfo(found);
        return 1;
    }
    int i = add_peer(s, 1);
    if (i >= 0 && connect(s, found->ai_addr, (int)found->ai_addrlen) && !would_wait(last_error())) {
        drop(i, 0);
        i = -1;
    }
    freeaddrinfo(found);
    return i < 0 ? 4 : 0;
}

// Asks the local network who has a game on this port; answers come as events 5: "address\ntitle".
void bnet_look(int32_t port) {
    if (!start()) return;
    if (ear == BAD) open_ear(0);
    if (ear == BAD) return;
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sendto(ear, "blood?", 6, 0, (struct sockaddr*)&a, sizeof(a));
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sendto(ear, "blood?", 6, 0, (struct sockaddr*)&a, sizeof(a));
}

// What the host answers to those who look; empty hides it.
void bnet_title(const char* text, size_t len) {
    if (len > sizeof(title) - 1) len = sizeof(title) - 1;
    memcpy(title, text, len);
    title[len] = 0;
}

// One packet: "blood." + word + kind + data. Kinds: 0 hello, 1 data, 2 "I hear you", 3 "and I you".
static void packet(Peer* p, int kind, const uint8_t* data, size_t len) {
    uint8_t b[1500];
    if (ear == BAD || len > sizeof(b) - 15) return;
    memcpy(b, "blood.", 6);
    memcpy(b + 6, p->word, 8);
    b[14] = (uint8_t)kind;
    if (len) memcpy(b + 15, data, len);
    sendto(ear, (const char*)b, (int)(15 + len), 0, (struct sockaddr*)&p->way, sizeof(p->way));
}

static void hear_packet(const uint8_t* b, int n, const struct sockaddr_in* from) {
    for (int i = 0; i < MOST_PEERS; i++) {
        Peer* p = &peers[i];
        if (!p->used || !p->has_word || memcmp(p->word, b + 6, 8)) continue;
        if (listener != BAD) {
            // The way back may change while a player is behind a router.
            p->way = *from;
            // Only when the player has heard us too.
            if (b[14] == 1 || b[14] == 3) p->open = 1;
        } else if (p->way.sin_addr.s_addr != from->sin_addr.s_addr) return;
        if (b[14] == 0 && listener != BAD) packet(p, 2, NULL, 0);
        if (b[14] == 2) {
            p->open = 1;
            packet(p, 3, NULL, 0);
        }
        if (b[14] == 1) tell(3, i + 1, b + 15, (size_t)(n - 15));
        return;
    }
}

// Players knock until they are heard, and later so that routers keep the way open.
static void knock_again(void) {
    if (listener != BAD || ear == BAD) return;
    uint64_t t = now_ms();
    for (int i = 0; i < MOST_PEERS; i++) {
        Peer* p = &peers[i];
        if (!p->used || !p->has_word || t < p->knocked) continue;
        p->knocked = t + (p->open ? 5000 : 300);
        packet(p, 0, NULL, 0);
    }
}

// The word for quick messages of a connection; answers 0 when there is no way for them.
int32_t bnet_door(int32_t to, uint8_t* out) {
    static uint64_t seed;
    if (to < 1 || to > MOST_PEERS || !peers[to - 1].used || ear == BAD) return 0;
    Peer* p = &peers[to - 1];
#ifdef _WIN32
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    seed ^= (uint64_t)q.QuadPart;
#else
    struct timespec q;
    clock_gettime(CLOCK_REALTIME, &q);
    seed ^= (uint64_t)q.tv_nsec << 20 ^ (uint64_t)q.tv_sec;
#endif
    seed ^= (uint64_t)time(NULL) << 32 ^ (uint64_t)(uintptr_t)p;
    for (int k = 0; k < 4; k++) {
        seed += 0x9E3779B97F4A7C15ull;
        seed = (seed ^ (seed >> 30)) * 0xBF58476D1CE4E5B9ull;
        seed = (seed ^ (seed >> 27)) * 0x94D049BB133111EBull;
        seed ^= seed >> 31;
    }
    memcpy(p->word, &seed, 8);
    p->has_word = 1;
    memcpy(out, p->word, 8);
    return 1;
}

// A player has got the word from the host.
void bnet_knock(const uint8_t* word, size_t len) {
    if (len != 8 || listener != BAD || !open_ear(0)) return;
    for (int i = 0; i < MOST_PEERS; i++) {
        Peer* p = &peers[i];
        socklen_t n = sizeof(p->way);
        if (!p->used || getpeername(p->s, (struct sockaddr*)&p->way, &n)) continue;
        memcpy(p->word, word, 8);
        p->has_word = 1;
        p->open = 0;
        p->knocked = 0;
        return;
    }
}

static void hear(void) {
    knock_again();
    if (ear == BAD) return;
    for (int turn = 0; turn < 512; turn++) {
        char b[1501];
        struct sockaddr_in a;
        socklen_t al = sizeof(a);
        int n = (int)recvfrom(ear, b, sizeof(b) - 1, 0, (struct sockaddr*)&a, &al);
        if (n <= 0) return;
        b[n] = 0;
        if (n >= 15 && !memcmp(b, "blood.", 6)) hear_packet((const uint8_t*)b, n, &a);
        else if (n == 6 && !memcmp(b, "blood?", 6)) {
            if (listener != BAD && title[0]) {
                char out[260];
                int k = join(out, sizeof(out), "blood!", title, "");
                sendto(ear, out, k, 0, (struct sockaddr*)&a, al);
            }
        } else if (n > 6 && !memcmp(b, "blood!", 6) && listener == BAD) {
            char out[460], ip[32];
            b[400] = 0;
            inet_ntop(AF_INET, &a.sin_addr, ip, sizeof(ip));
            int k = join(out, sizeof(out), ip, "\n", b + 6);
            tell(5, 0, out, (size_t)k);
        }
    }
}

// Moves bytes and answers the next event: 0 none, 1 connected, 2 gone, 3 a message, 4 could not
// connect, 5 a game nearby. `from` is the number of the other side, `len` the length for bnet_take.
int32_t bnet_poll(int32_t* from, int32_t* len) {
    if (!first) {
        if (listener != BAD) {
            for (;;) {
                Sock s = accept(listener, NULL, NULL);
                if (s == BAD) break;
                int i = add_peer(s, 0);
                if (i >= 0) {
                    peers[i].told = 1;
                    tell(1, i + 1, NULL, 0);
                }
            }
        }
        for (int i = 0; i < MOST_PEERS; i++) {
            Peer* p = &peers[i];
            if (!p->used) continue;
            if (p->connecting) {
                fd_set w, e;
                struct timeval t = {0, 0};
                FD_ZERO(&w);
                FD_ZERO(&e);
                FD_SET(p->s, &w);
                FD_SET(p->s, &e);
                int n = select((int)p->s + 1, NULL, &w, &e, &t);
                if (n > 0) {
                    int bad = 0;
                    socklen_t bl = sizeof(bad);
                    getsockopt(p->s, SOL_SOCKET, SO_ERROR, (char*)&bad, &bl);
                    if (bad || FD_ISSET(p->s, &e)) {
                        drop(i, 1);
                        continue;
                    }
                    p->connecting = 0;
                    p->told = 1;
                    tell(1, i + 1, NULL, 0);
                } else continue;
            }
            push_out(i);
            if (peers[i].used) pull_in(i);
        }
        hear();
    }
    if (!first) return 0;
    *from = first->from;
    *len = (int32_t)first->len;
    return first->kind;
}

// Copies the event of the last bnet_poll and forgets it.
void bnet_take(uint8_t* out, size_t cap) {
    if (!first) return;
    Event* e = first;
    if (out && e->len <= cap) memcpy(out, e->data, e->len);
    first = e->next;
    if (!first) last = NULL;
    free(e);
}

// Queues a message; answers how many bytes wait to be sent, or -1 when the other side is gone.
int32_t bnet_send(int32_t to, const uint8_t* data, size_t len) {
    if (to < 1 || to > MOST_PEERS || !peers[to - 1].used || len > MOST_MESSAGE) return -1;
    Peer* p = &peers[to - 1];
    if (p->out_len + len + 4 > MOST_WAITING || !grow(&p->out, &p->out_cap, p->out_len + len + 4)) {
        drop(to - 1, 1);
        return -1;
    }
    uint8_t* h = p->out + p->out_len;
    for (int k = 0; k < 4; k++) h[k] = (uint8_t)(len >> (8 * k));
    memcpy(h + 4, data, len);
    p->out_len += len + 4;
    if (!p->connecting) push_out(to - 1);
    return peers[to - 1].used ? (int32_t)peers[to - 1].out_len : -1;
}

// A message that may be lost, but never waits. Without an open way it goes as usual.
int32_t bnet_send_fast(int32_t to, const uint8_t* data, size_t len) {
    if (to < 1 || to > MOST_PEERS || !peers[to - 1].used) return -1;
    Peer* p = &peers[to - 1];
    if (!p->open || len > 1200) return bnet_send(to, data, len);
    packet(p, 1, data, len);
    return 0;
}

void bnet_kick(int32_t to) {
    if (to < 1 || to > MOST_PEERS || !peers[to - 1].used) return;
    push_out(to - 1);
    drop(to - 1, 0);
}

// The addresses of this computer in local networks, one in a line.
int32_t bnet_address(uint8_t* out, int32_t cap) {
    int n = 0;
    if (!start()) return 0;
#ifdef _WIN32
    ULONG size = 32768;
    IP_ADAPTER_ADDRESSES* all = (IP_ADAPTER_ADDRESSES*)malloc(size);
    if (!all) return 0;
    if (GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, NULL, all, &size) == 0) {
        for (IP_ADAPTER_ADDRESSES* a = all; a; a = a->Next) {
            if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
            for (IP_ADAPTER_UNICAST_ADDRESS* u = a->FirstUnicastAddress; u; u = u->Next) {
                char ip[32];
                inet_ntop(AF_INET, &((struct sockaddr_in*)u->Address.lpSockaddr)->sin_addr, ip, sizeof(ip));
                if (!strncmp(ip, "169.254.", 8)) continue;
                int k = join((char*)out + n, cap - n, n ? "\n" : "", ip, "");
                if (k > 0 && n + k < cap) n += k;
            }
        }
    }
    free(all);
#else
    struct ifaddrs *all = NULL;
    if (getifaddrs(&all)) return 0;
    for (struct ifaddrs* a = all; a; a = a->ifa_next) {
        if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || (a->ifa_flags & IFF_LOOPBACK)) continue;
        char ip[32];
        inet_ntop(AF_INET, &((struct sockaddr_in*)a->ifa_addr)->sin_addr, ip, sizeof(ip));
        int k = join((char*)out + n, cap - n, n ? "\n" : "", ip, "");
        if (k > 0 && n + k < cap) n += k;
    }
    freeifaddrs(all);
#endif
    return n;
}

// --- The console of a server: lines typed there -----------------------------------

static char g_line[4096];
static int g_line_size;

#ifdef _WIN32
static CRITICAL_SECTION g_line_lock;
static char g_typed[8192];
static volatile LONG g_typed_size;

static DWORD WINAPI console_reader(LPVOID unused) {
    (void)unused;
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    int real = GetConsoleMode(in, &mode) != 0;
    for (;;) {
        char part[2048];
        wchar_t wide[512];
        DWORD n = 0;
        if (real) {
            if (!ReadConsoleW(in, wide, 512, &n, NULL)) return 0;
            n = (DWORD)WideCharToMultiByte(CP_UTF8, 0, wide, (int)n, part, sizeof part, NULL, NULL);
        } else if (!ReadFile(in, part, sizeof part, &n, NULL) || n == 0) return 0;
        EnterCriticalSection(&g_line_lock);
        if (g_typed_size + (LONG)n < (LONG)sizeof g_typed) {
            memcpy(g_typed + g_typed_size, part, n);
            g_typed_size += (LONG)n;
        }
        LeaveCriticalSection(&g_line_lock);
    }
}

void bnet_console_open(void) {
    SetConsoleOutputCP(65001);
    InitializeCriticalSection(&g_line_lock);
    HANDLE t = CreateThread(NULL, 0, console_reader, NULL, 0, NULL);
    if (t) CloseHandle(t);
}

static int console_more(char* out, int cap) {
    EnterCriticalSection(&g_line_lock);
    int n = g_typed_size < cap ? (int)g_typed_size : cap;
    memcpy(out, g_typed, (size_t)n);
    memmove(g_typed, g_typed + n, (size_t)(g_typed_size - n));
    g_typed_size -= n;
    LeaveCriticalSection(&g_line_lock);
    return n;
}
#else
static int g_console_open;

void bnet_console_open(void) { g_console_open = 1; }

static int console_more(char* out, int cap) {
    if (!g_console_open) return 0;
    fd_set set;
    struct timeval none = { 0, 0 };
    FD_ZERO(&set);
    FD_SET(0, &set);
    if (select(1, &set, NULL, NULL, &none) <= 0) return 0;
    ssize_t n = read(0, out, (size_t)cap);
    // Without a terminal, as under systemd, there is nobody to listen to.
    if (n <= 0) { g_console_open = 0; return 0; }
    return (int)n;
}
#endif

// Seconds of this day by the clock on the wall.
int32_t bnet_day_clock(void) {
#ifdef _WIN32
    SYSTEMTIME t;
    GetLocalTime(&t);
    return t.wHour * 3600 + t.wMinute * 60 + t.wSecond;
#else
    time_t now = time(NULL);
    struct tm here;
    localtime_r(&now, &here);
    return here.tm_hour * 3600 + here.tm_min * 60 + here.tm_sec;
#endif
}

// The next whole line in UTF-8, or -1.
int32_t bnet_console_line(uint8_t* out, int32_t cap) {
    if (g_line_size < (int)sizeof g_line) g_line_size += console_more(g_line + g_line_size, (int)sizeof g_line - g_line_size);
    for (int i = 0; i < g_line_size; i++) {
        if (g_line[i] != '\n' && g_line[i] != '\r') continue;
        int n = i < cap ? i : cap;
        memcpy(out, g_line, (size_t)n);
        memmove(g_line, g_line + i + 1, (size_t)(g_line_size - i - 1));
        g_line_size -= i + 1;
        return n;
    }
    if (g_line_size == (int)sizeof g_line) g_line_size = 0;
    return -1;
}
