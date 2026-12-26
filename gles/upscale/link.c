// What the library of NVIDIA expects from the C++ runtime of Microsoft; the DLL is built without it.
#include <windows.h>
#include <process.h>
void* __cdecl operator_new_(size_t n) __asm__("??2@YAPEAX_K@Z");
void* __cdecl operator_new_(size_t n) { return HeapAlloc(GetProcessHeap(), 0, n ? n : 1); }
void __cdecl operator_delete_(void* p) __asm__("??3@YAXPEAX@Z");
void __cdecl operator_delete_(void* p) { if (p) HeapFree(GetProcessHeap(), 0, p); }
static void stop(void) { TerminateProcess(GetCurrentProcess(), 3); }
void* imp_bad_alloc __asm__("__imp_?_Xbad_alloc@std@@YAXXZ") = (void*)stop;
void* imp_length __asm__("__imp_?_Xlength_error@std@@YAXPEBD@Z") = (void*)stop;
int _fltused = 0x9875;
// Statics made on first use, as in thread_safe_statics.cpp.
int _Init_global_epoch = (int)0x80000000;
__thread int _Init_thread_epoch = (int)0x80000000;
static SRWLOCK lock = SRWLOCK_INIT;
void __cdecl _Init_thread_header(int* once) {
    for (;;) {
        AcquireSRWLockExclusive(&lock);
        if (*once == 0) { *once = -1; ReleaseSRWLockExclusive(&lock); return; }
        if (*once != -1) { _Init_thread_epoch = _Init_global_epoch; ReleaseSRWLockExclusive(&lock); return; }
        ReleaseSRWLockExclusive(&lock);
        Sleep(1);
    }
}
void __cdecl _Init_thread_footer(int* once) {
    AcquireSRWLockExclusive(&lock);
    _Init_global_epoch++;
    *once = _Init_global_epoch;
    _Init_thread_epoch = _Init_global_epoch;
    ReleaseSRWLockExclusive(&lock);
}
int __cdecl atexit(void(__cdecl* f)(void)) { return 0; }
// Checks of the stack and of calls.
unsigned long long __security_cookie = 0x2B992DDFA232ull;
__asm__(".globl __security_check_cookie\n__security_check_cookie:\n  cmpq __security_cookie(%rip), %rcx\n  jne 1f\n  ret\n1: int3\n  hlt\n"
        ".globl __GSHandlerCheck\n__GSHandlerCheck:\n  movl $1, %eax\n  ret\n"
        ".globl __GSHandlerCheck_EH\n__GSHandlerCheck_EH:\n  jmp __CxxFrameHandler3\n");
static void fine(void) {}
void* guard_ __asm__("__guard_check_icall_fptr") = (void*)fine;
// Memory of threads.
unsigned int _tls_index = 0;
__attribute__((section(".tls"))) char _tls_start = 0;
__attribute__((section(".tls$ZZZ"))) char _tls_end = 0;
__attribute__((section(".CRT$XLA"))) PIMAGE_TLS_CALLBACK __xl_a = 0;
__attribute__((section(".CRT$XLZ"))) PIMAGE_TLS_CALLBACK __xl_z = 0;
const IMAGE_TLS_DIRECTORY64 _tls_used = {(ULONGLONG)&_tls_start, (ULONGLONG)&_tls_end, (ULONGLONG)&_tls_index, (ULONGLONG)(&__xl_a + 1), 0, 0};
// Runs what must run before anything else.
typedef void(__cdecl* Start)(void);
typedef int(__cdecl* StartC)(void);
__attribute__((section(".CRT$XIA"))) StartC first_c = 0;
__attribute__((section(".CRT$XIZ"))) StartC last_c = 0;
__attribute__((section(".CRT$XCA"))) Start first = 0;
__attribute__((section(".CRT$XCZ"))) Start last = 0;
BOOL WINAPI DllMain(HINSTANCE self, DWORD why, LPVOID unused);
BOOL WINAPI entry(HINSTANCE self, DWORD why, LPVOID unused) {
    if (why == DLL_PROCESS_ATTACH) {
        for (StartC* f = &first_c; f < &last_c; f++) if (*f) (*f)();
        for (Start* f = &first; f < &last; f++) if (*f) (*f)();
    }
    return DllMain(self, why, unused);
}
__asm__(".globl ___chkstk_ms\n___chkstk_ms:\n  push %rcx\n  push %rax\n  cmp $0x1000, %rax\n  lea 24(%rsp), %rcx\n  jb 2f\n1: sub $0x1000, %rcx\n  test %rcx, (%rcx)\n  sub $0x1000, %rax\n  cmp $0x1000, %rax\n  ja 1b\n2: sub %rax, %rcx\n  test %rcx, (%rcx)\n  pop %rax\n  pop %rcx\n  ret\n");
