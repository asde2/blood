// blood_upscale.dll: NVIDIA DLSS and AMD FSR for the engine.
//
// Works on the Direct3D 11 device of ANGLE. DLSS runs right there; FSR needs Direct3D 12, so a
// second device on the same video card shares the pictures. All pictures are made here and
// handed to OpenGL ES as EGL images. Anything that goes wrong is told in words and never
// stops the game: the engine then uses its own way.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d11_4.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdint.h>
#include "nvsdk_ngx_helpers.h"
#undef FFX_API_ENTRY
#include "api/include/ffx_api.h"
#include "upscalers/include/ffx_upscale.h"

#undef OUT
#define OUT __declspec(dllexport)
#define PROJECT_ID "b10d3e51-6a1e-4c6b-9d52-7f1e0c5a9b27"

// OpenGL ES draws into COLOR and PACKED (moves and depth together, because ANGLE takes only
// pictures with four channels), and reads RESULT.
enum { COLOR, DEPTH, MOVE, RESULT, PACKED, PICTURES };
#define SHARED 4

static struct {
    int kind;  // 1 DLSS, 2 FSR
    int width, height, big_width, big_height;
    ID3D11Device* device;
    ID3D11DeviceContext* context;
    ID3D11Texture2D* pictures[PICTURES];
    // Splits PACKED into DEPTH and MOVE, with a state of its own, so that ANGLE notices nothing.
    ID3D11DeviceContext1* context1;
    ID3DDeviceContextState* own_state;
    ID3D11ComputeShader* splitter;
    ID3D11ShaderResourceView* reads[3];
    ID3D11UnorderedAccessView* writes[2];
    // DLSS
    int ngx;  // 0 not tried, 1 works, -1 does not
    NVSDK_NGX_Parameter* params;
    NVSDK_NGX_Handle* feature;
    // FSR
    HMODULE ffx;
    PfnFfxCreateContext create;
    PfnFfxDestroyContext destroy;
    PfnFfxDispatch dispatch;
    PfnFfxQuery query;
    ffxContext fsr;
    ID3D12Device* device12;
    ID3D12CommandQueue* queue;
    ID3D12CommandAllocator* allocators[3];
    ID3D12GraphicsCommandList* list;
    ID3D12Resource* shared[SHARED];
    ID3D11DeviceContext4* context4;
    ID3D11Fence* fence11;
    ID3D12Fence* fence12;
    HANDLE wake;
    UINT64 ticks;
    UINT64 used[3];
    int turn;
} s;

static wchar_t folder[1024];
static char note[600];

static void say(const char* text, unsigned code) {
    if (code) wsprintfA(note, "%s (0x%08X)", text, code);
    else wsprintfA(note, "%s", text);
}

#define DROP(type, p) do { if (p) { type##_Release(p); p = NULL; } } while (0)

BOOL WINAPI DllMain(HINSTANCE self, DWORD why, LPVOID unused) {
    if (why == DLL_PROCESS_ATTACH) {
        DWORD n = GetModuleFileNameW(self, folder, 1000);
        while (n > 0 && folder[n - 1] != L'\\') n--;
        folder[n > 0 ? n - 1 : 0] = 0;
    }
    return TRUE;
}

// What went well or wrong, for people.
OUT const char* up_note(void) { return note; }

static int make_picture(int k, int w, int h, DXGI_FORMAT format, UINT bind, UINT misc) {
    D3D11_TEXTURE2D_DESC d;
    memset(&d, 0, sizeof(d));
    d.Width = w;
    d.Height = h;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Format = format;
    d.SampleDesc.Count = 1;
    d.BindFlags = bind;
    d.MiscFlags = misc;
    HRESULT r = ID3D11Device_CreateTexture2D(s.device, &d, NULL, &s.pictures[k]);
    if (FAILED(r)) {
        say("не создалась картинка для апскейлера", r);
        return 0;
    }
    return 1;
}

// --- Splitting ------------------------------------------------------------------

static const char splitter_text[] =
#ifdef CHECK
    "Texture2D<float4> packed : register(t0); Texture2D<float4> color : register(t1);"
    "RWTexture2D<float4> result : register(u0);"
    "[numthreads(8, 8, 1)] void main(uint3 p : SV_DispatchThreadID) {"
    "  float4 v = packed[p.xy / 2]; result[p.xy] = p.x < 640 ? (p.y < 360 ? float4(v.z, v.z, v.z, 1) : float4(abs(v.xy) * 200, 0, 1)) : color[p.xy / 2]; }";
#else
    "Texture2D<float4> packed : register(t0);"
    "RWTexture2D<float> depth : register(u0); RWTexture2D<float2> move : register(u1);"
    "[numthreads(8, 8, 1)] void main(uint3 p : SV_DispatchThreadID) {"
    "  float4 v = packed[p.xy]; depth[p.xy] = v.z; move[p.xy] = v.xy; }";
#endif

static int make_splitter(void) {
    HRESULT r;
    if (!s.splitter) {
        typedef HRESULT(WINAPI * Compile)(const void*, SIZE_T, const char*, const void*, void*, const char*, const char*, UINT, UINT, ID3DBlob**, ID3DBlob**);
        HMODULE lib = LoadLibraryW(L"d3dcompiler_47.dll");
        Compile compile = lib ? (Compile)(void*)GetProcAddress(lib, "D3DCompile") : NULL;
        ID3DBlob* code = NULL;
        if (!compile) {
            say("нет файла d3dcompiler_47.dll", 0);
            return 0;
        }
        r = compile(splitter_text, sizeof(splitter_text) - 1, NULL, NULL, NULL, "main", "cs_5_0", 0, 0, &code, NULL);
        if (SUCCEEDED(r)) {
            r = ID3D11Device_CreateComputeShader(s.device, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &s.splitter);
            ID3D10Blob_Release(code);
        }
        ID3D11Device1* device1 = NULL;
        if (SUCCEEDED(r)) r = ID3D11Device_QueryInterface(s.device, &IID_ID3D11Device1, (void**)&device1);
        if (SUCCEEDED(r)) {
            D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
            r = ID3D11Device1_CreateDeviceContextState(device1, 0, &level, 1, D3D11_SDK_VERSION, &IID_ID3D11Device, NULL, &s.own_state);
            ID3D11Device1_Release(device1);
        }
        if (SUCCEEDED(r)) r = ID3D11DeviceContext_QueryInterface(s.context, &IID_ID3D11DeviceContext1, (void**)&s.context1);
        if (FAILED(r)) {
            say("вычислительный шейдер не собрался", r);
            return 0;
        }
    }
    r = ID3D11Device_CreateShaderResourceView(s.device, (ID3D11Resource*)s.pictures[PACKED], NULL, &s.reads[0]);
#ifdef CHECK
    if (SUCCEEDED(r)) r = ID3D11Device_CreateShaderResourceView(s.device, (ID3D11Resource*)s.pictures[COLOR], NULL, &s.reads[1]);
    if (SUCCEEDED(r)) r = ID3D11Device_CreateUnorderedAccessView(s.device, (ID3D11Resource*)s.pictures[RESULT], NULL, &s.writes[0]);
#else
    if (SUCCEEDED(r)) r = ID3D11Device_CreateUnorderedAccessView(s.device, (ID3D11Resource*)s.pictures[DEPTH], NULL, &s.writes[0]);
    if (SUCCEEDED(r)) r = ID3D11Device_CreateUnorderedAccessView(s.device, (ID3D11Resource*)s.pictures[MOVE], NULL, &s.writes[1]);
#endif
    if (FAILED(r)) say("картинки апскейлера не подошли видеокарте", r);
    return SUCCEEDED(r);
}

static void split(void) {
    ID3DDeviceContextState* was = NULL;
    ID3D11DeviceContext1_SwapDeviceContextState(s.context1, s.own_state, &was);
    ID3D11DeviceContext_CSSetShader(s.context, s.splitter, NULL, 0);
    ID3D11DeviceContext_CSSetShaderResources(s.context, 0, 3, s.reads);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(s.context, 0, 2, s.writes, NULL);
#ifdef CHECK
    ID3D11DeviceContext_Dispatch(s.context, (s.big_width + 7) / 8, (s.big_height + 7) / 8, 1);
#else
    ID3D11DeviceContext_Dispatch(s.context, (s.width + 7) / 8, (s.height + 7) / 8, 1);
#endif
    ID3D11DeviceContext_ClearState(s.context);
    ID3D11DeviceContext1_SwapDeviceContextState(s.context1, was, NULL);
    if (was) ID3DDeviceContextState_Release(was);
}

// --- DLSS ---------------------------------------------------------------------

static void NVSDK_CONV hush(const char* message, NVSDK_NGX_Logging_Level level, NVSDK_NGX_Feature from) {}

static int open_dlss(void) {
    if (s.ngx) return s.ngx > 0;
    s.ngx = -1;
    wchar_t dll[1100];
    wsprintfW(dll, L"%s\\nvngx_dlss.dll", folder);
    if (GetFileAttributesW(dll) == INVALID_FILE_ATTRIBUTES) {
        say("рядом с игрой нет файла nvngx_dlss.dll", 0);
        return 0;
    }
    wchar_t temp[1024];
    DWORD n = GetTempPathW(1000, temp);
    if (n == 0 || n > 1000) lstrcpyW(temp, L".");
    const wchar_t* list[1] = {folder};
    NVSDK_NGX_FeatureCommonInfo info;
    memset(&info, 0, sizeof(info));
    info.PathListInfo.Path = list;
    info.PathListInfo.Length = 1;
    info.LoggingInfo.LoggingCallback = hush;
    info.LoggingInfo.MinimumLoggingLevel = NVSDK_NGX_LOGGING_LEVEL_OFF;
    info.LoggingInfo.DisableOtherLoggingSinks = true;
    NVSDK_NGX_Result r = NVSDK_NGX_D3D11_Init_with_ProjectID(PROJECT_ID, NVSDK_NGX_ENGINE_TYPE_CUSTOM, "1.0", temp, s.device, &info, NVSDK_NGX_Version_API);
    if (NVSDK_NGX_FAILED(r)) {
        say(r == NVSDK_NGX_Result_FAIL_FeatureNotSupported ? "для DLSS нужна видеокарта GeForce RTX" : "DLSS не запустился, проверь драйвер NVIDIA", r);
        return 0;
    }
    r = NVSDK_NGX_D3D11_GetCapabilityParameters(&s.params);
    if (NVSDK_NGX_FAILED(r) || !s.params) {
        say("драйвер NVIDIA слишком старый для DLSS", r);
        NVSDK_NGX_D3D11_Shutdown1(s.device);
        return 0;
    }
    int can = 0, old = 0, why = 0;
    NVSDK_NGX_Parameter_GetI(s.params, NVSDK_NGX_Parameter_SuperSampling_NeedsUpdatedDriver, &old);
    NVSDK_NGX_Parameter_GetI(s.params, NVSDK_NGX_Parameter_SuperSampling_FeatureInitResult, &why);
    r = NVSDK_NGX_Parameter_GetI(s.params, NVSDK_NGX_Parameter_SuperSampling_Available, &can);
    if (NVSDK_NGX_FAILED(r) || !can) {
        say(old ? "обнови драйвер NVIDIA: этот слишком старый для DLSS" : "эта видеокарта не умеет DLSS", (unsigned)why);
        NVSDK_NGX_D3D11_DestroyParameters(s.params);
        s.params = NULL;
        NVSDK_NGX_D3D11_Shutdown1(s.device);
        return 0;
    }
    s.ngx = 1;
    return 1;
}

static int start_dlss(void) {
    if (!open_dlss()) return 0;
    float part = (float)s.width / (float)s.big_width;
    NVSDK_NGX_DLSS_Create_Params c;
    memset(&c, 0, sizeof(c));
    c.Feature.InWidth = s.width;
    c.Feature.InHeight = s.height;
    c.Feature.InTargetWidth = s.big_width;
    c.Feature.InTargetHeight = s.big_height;
    c.Feature.InPerfQualityValue = part > 0.95f ? NVSDK_NGX_PerfQuality_Value_DLAA
        : part > 0.62f ? NVSDK_NGX_PerfQuality_Value_MaxQuality
        : part > 0.54f ? NVSDK_NGX_PerfQuality_Value_Balanced
        : part > 0.42f ? NVSDK_NGX_PerfQuality_Value_MaxPerf : NVSDK_NGX_PerfQuality_Value_UltraPerformance;
    c.InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_MVLowRes | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
    NVSDK_NGX_Result r = NGX_D3D11_CREATE_DLSS_EXT(s.context, &s.feature, s.params, &c);
    if (NVSDK_NGX_FAILED(r) || !s.feature) {
        say("DLSS не взял такой размер картинки", r);
        s.feature = NULL;
        return 0;
    }
    say("DLSS работает", 0);
    return 1;
}

// --- FSR ----------------------------------------------------------------------

static void finish_queue(void) {
    if (!s.queue || !s.fence12) return;
    UINT64 at = ++s.ticks;
    ID3D11DeviceContext4_Signal(s.context4, s.fence11, at);
    ID3D11DeviceContext_Flush(s.context);
    ID3D12CommandQueue_Wait(s.queue, s.fence12, at);
    at = ++s.ticks;
    ID3D12CommandQueue_Signal(s.queue, s.fence12, at);
    if (ID3D12Fence_GetCompletedValue(s.fence12) < at && s.wake) {
        ID3D12Fence_SetEventOnCompletion(s.fence12, at, s.wake);
        WaitForSingleObject(s.wake, 2000);
    }
}

static int open_fsr(void) {
    if (s.queue) return 1;
    wchar_t dll[1100];
    if (!s.ffx) {
        wsprintfW(dll, L"%s\\amd_fidelityfx_upscaler_dx12.dll", folder);
        if (GetFileAttributesW(dll) == INVALID_FILE_ATTRIBUTES) {
            say("рядом с игрой нет файла amd_fidelityfx_upscaler_dx12.dll", 0);
            return 0;
        }
        wsprintfW(dll, L"%s\\amd_fidelityfx_loader_dx12.dll", folder);
        s.ffx = LoadLibraryExW(dll, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!s.ffx) {
            say("не открылся amd_fidelityfx_loader_dx12.dll", GetLastError());
            return 0;
        }
        s.create = (PfnFfxCreateContext)(void*)GetProcAddress(s.ffx, "ffxCreateContext");
        s.destroy = (PfnFfxDestroyContext)(void*)GetProcAddress(s.ffx, "ffxDestroyContext");
        s.dispatch = (PfnFfxDispatch)(void*)GetProcAddress(s.ffx, "ffxDispatch");
        s.query = (PfnFfxQuery)(void*)GetProcAddress(s.ffx, "ffxQuery");
    }
    if (!s.create || !s.destroy || !s.dispatch || !s.query) {
        say("в amd_fidelityfx_loader_dx12.dll нет нужных функций", 0);
        return 0;
    }
    HMODULE d3d12 = LoadLibraryW(L"d3d12.dll");
    PFN_D3D12_CREATE_DEVICE make = d3d12 ? (PFN_D3D12_CREATE_DEVICE)(void*)GetProcAddress(d3d12, "D3D12CreateDevice") : NULL;
    if (!make) {
        say("для FSR нужен DirectX 12", 0);
        return 0;
    }
    // The same video card as OpenGL ES uses.
    IDXGIDevice* dxgi = NULL;
    IDXGIAdapter* card = NULL;
    HRESULT r = ID3D11Device_QueryInterface(s.device, &IID_IDXGIDevice, (void**)&dxgi);
    if (SUCCEEDED(r)) {
        r = IDXGIDevice_GetAdapter(dxgi, &card);
        IDXGIDevice_Release(dxgi);
    }
    if (SUCCEEDED(r)) {
        r = make((IUnknown*)card, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void**)&s.device12);
        IDXGIAdapter_Release(card);
    }
    if (FAILED(r)) {
        say("видеокарта не открылась через DirectX 12", r);
        return 0;
    }
    D3D12_COMMAND_QUEUE_DESC q;
    memset(&q, 0, sizeof(q));
    q.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    r = ID3D12Device_CreateCommandQueue(s.device12, &q, &IID_ID3D12CommandQueue, (void**)&s.queue);
    for (int i = 0; i < 3 && SUCCEEDED(r); i++)
        r = ID3D12Device_CreateCommandAllocator(s.device12, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator, (void**)&s.allocators[i]);
    if (SUCCEEDED(r)) r = ID3D12Device_CreateCommandList(s.device12, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, s.allocators[0], NULL, &IID_ID3D12GraphicsCommandList, (void**)&s.list);
    if (SUCCEEDED(r)) r = ID3D12GraphicsCommandList_Close(s.list);
    // One clock for both devices.
    if (SUCCEEDED(r)) r = ID3D12Device_CreateFence(s.device12, 0, D3D12_FENCE_FLAG_SHARED, &IID_ID3D12Fence, (void**)&s.fence12);
    HANDLE h = NULL;
    if (SUCCEEDED(r)) r = ID3D12Device_CreateSharedHandle(s.device12, (ID3D12DeviceChild*)s.fence12, NULL, GENERIC_ALL, NULL, &h);
    if (SUCCEEDED(r)) {
        ID3D11Device5* device5 = NULL;
        r = ID3D11Device_QueryInterface(s.device, &IID_ID3D11Device5, (void**)&device5);
        if (SUCCEEDED(r)) {
            r = ID3D11Device5_OpenSharedFence(device5, h, &IID_ID3D11Fence, (void**)&s.fence11);
            ID3D11Device5_Release(device5);
        }
        if (SUCCEEDED(r)) r = ID3D11DeviceContext_QueryInterface(s.context, &IID_ID3D11DeviceContext4, (void**)&s.context4);
        CloseHandle(h);
    }
    if (FAILED(r)) {
        say("DirectX 11 и 12 не договорились", r);
        return 0;
    }
    if (!s.wake) s.wake = CreateEventW(NULL, FALSE, FALSE, NULL);
    return 1;
}

static void close_fsr(void) {
    if (s.fence11 && s.context4) finish_queue();
    DROP(ID3D11Fence, s.fence11);
    DROP(ID3D12Fence, s.fence12);
    DROP(ID3D11DeviceContext4, s.context4);
    DROP(ID3D12GraphicsCommandList, s.list);
    for (int i = 0; i < 3; i++) DROP(ID3D12CommandAllocator, s.allocators[i]);
    DROP(ID3D12CommandQueue, s.queue);
    DROP(ID3D12Device, s.device12);
    s.ticks = 0;
    memset(s.used, 0, sizeof(s.used));
}

static int start_fsr(void) {
    if (!open_fsr()) {
        close_fsr();
        return 0;
    }
    for (int k = 0; k < SHARED; k++) {
        IDXGIResource1* give = NULL;
        HANDLE h = NULL;
        HRESULT r = ID3D11Texture2D_QueryInterface(s.pictures[k], &IID_IDXGIResource1, (void**)&give);
        if (SUCCEEDED(r)) {
            r = IDXGIResource1_CreateSharedHandle(give, NULL, DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE, NULL, &h);
            IDXGIResource1_Release(give);
        }
        if (SUCCEEDED(r)) {
            r = ID3D12Device_OpenSharedHandle(s.device12, h, &IID_ID3D12Resource, (void**)&s.shared[k]);
            CloseHandle(h);
        }
        if (FAILED(r)) {
            say("DirectX 12 не увидел картинку", r);
            return 0;
        }
    }
    struct ffxCreateBackendDX12Desc { ffxCreateContextDescHeader header; ID3D12Device* device; } backend;
    memset(&backend, 0, sizeof(backend));
    backend.header.type = 2;  // FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12
    backend.device = s.device12;
    struct ffxCreateContextDescUpscaleVersion version;
    memset(&version, 0, sizeof(version));
    version.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE_VERSION;
    version.header.pNext = &backend.header;
    version.version = FFX_UPSCALER_VERSION;
    struct ffxCreateContextDescUpscale c;
    memset(&c, 0, sizeof(c));
    c.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    c.header.pNext = &version.header;
    c.flags = FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE | FFX_UPSCALE_ENABLE_AUTO_EXPOSURE;
    c.maxRenderSize.width = s.width;
    c.maxRenderSize.height = s.height;
    c.maxUpscaleSize.width = s.big_width;
    c.maxUpscaleSize.height = s.big_height;
    ffxReturnCode_t r = s.create(&s.fsr, &c.header, NULL);
    if (r != FFX_API_RETURN_OK) {
        s.fsr = NULL;
        say("FSR не запустился на этой видеокарте", 0x100 + r);
        return 0;
    }
    struct ffxQueryGetProviderVersion v;
    memset(&v, 0, sizeof(v));
    v.header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
    if (s.query(&s.fsr, &v.header) == FFX_API_RETURN_OK && v.versionName) wsprintfA(note, "FSR %s работает", v.versionName);
    else say("FSR работает", 0);
    return 1;
}

static struct FfxApiResource picture12(int k, uint32_t format, int w, int h, uint32_t state) {
    struct FfxApiResource r;
    memset(&r, 0, sizeof(r));
    r.resource = s.shared[k];
    r.state = state;
    r.description.type = FFX_API_RESOURCE_TYPE_TEXTURE2D;
    r.description.format = format;
    r.description.width = w;
    r.description.height = h;
    r.description.depth = 1;
    r.description.mipCount = 1;
    r.description.usage = k == RESULT ? FFX_API_RESOURCE_USAGE_UAV : FFX_API_RESOURCE_USAGE_READ_ONLY;
    return r;
}

static void turn_pictures(int to_work) {
    D3D12_RESOURCE_BARRIER b[SHARED];
    memset(b, 0, sizeof(b));
    for (int k = 0; k < SHARED; k++) {
        D3D12_RESOURCE_STATES work = k == RESULT ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS : D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        b[k].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b[k].Transition.pResource = s.shared[k];
        b[k].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        b[k].Transition.StateBefore = to_work ? D3D12_RESOURCE_STATE_COMMON : work;
        b[k].Transition.StateAfter = to_work ? work : D3D12_RESOURCE_STATE_COMMON;
    }
    ID3D12GraphicsCommandList_ResourceBarrier(s.list, SHARED, b);
}

static int run_fsr(float jitter_x, float jitter_y, float ms, int fresh, float near_plane, float far_plane, float fov) {
    s.turn = (s.turn + 1) % 3;
    // The video card may still be busy with what this memory held three frames ago.
    if (ID3D12Fence_GetCompletedValue(s.fence12) < s.used[s.turn]) {
        ID3D12Fence_SetEventOnCompletion(s.fence12, s.used[s.turn], s.wake);
        if (WaitForSingleObject(s.wake, 2000) != WAIT_OBJECT_0) {
            say("FSR завис", 0);
            return 0;
        }
    }
    HRESULT hr = ID3D12CommandAllocator_Reset(s.allocators[s.turn]);
    if (SUCCEEDED(hr)) hr = ID3D12GraphicsCommandList_Reset(s.list, s.allocators[s.turn], NULL);
    if (FAILED(hr)) {
        say("DirectX 12 остановился", hr);
        return 0;
    }
    turn_pictures(1);
    struct ffxDispatchDescUpscale d;
    memset(&d, 0, sizeof(d));
    d.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    d.commandList = s.list;
    d.color = picture12(COLOR, FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, s.width, s.height, FFX_API_RESOURCE_STATE_COMPUTE_READ);
    d.depth = picture12(DEPTH, FFX_API_SURFACE_FORMAT_R32_FLOAT, s.width, s.height, FFX_API_RESOURCE_STATE_COMPUTE_READ);
    d.motionVectors = picture12(MOVE, FFX_API_SURFACE_FORMAT_R16G16_FLOAT, s.width, s.height, FFX_API_RESOURCE_STATE_COMPUTE_READ);
    d.output = picture12(RESULT, FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, s.big_width, s.big_height, FFX_API_RESOURCE_STATE_UNORDERED_ACCESS);
    d.jitterOffset.x = jitter_x;
    d.jitterOffset.y = jitter_y;
    // Moves come in parts of the picture.
    d.motionVectorScale.x = (float)s.width;
    d.motionVectorScale.y = (float)s.height;
    d.renderSize.width = s.width;
    d.renderSize.height = s.height;
    d.upscaleSize.width = s.big_width;
    d.upscaleSize.height = s.big_height;
    d.frameTimeDelta = ms;
    d.preExposure = 1.0f;
    d.reset = fresh != 0;
    d.cameraNear = near_plane;
    d.cameraFar = far_plane;
    d.cameraFovAngleVertical = fov;
    d.viewSpaceToMetersFactor = 1.0f;
    ffxReturnCode_t r = s.dispatch(&s.fsr, &d.header);
    turn_pictures(0);
    hr = ID3D12GraphicsCommandList_Close(s.list);
    if (r != FFX_API_RETURN_OK || FAILED(hr)) {
        say("FSR не справился с кадром", r != FFX_API_RETURN_OK ? 0x200 + r : (unsigned)hr);
        return 0;
    }
    // First Direct3D 11 finishes drawing, then FSR works, then Direct3D 11 goes on.
    UINT64 at = ++s.ticks;
    ID3D11DeviceContext4_Signal(s.context4, s.fence11, at);
    ID3D11DeviceContext_Flush(s.context);
    ID3D12CommandQueue_Wait(s.queue, s.fence12, at);
    ID3D12CommandList* lists[1] = {(ID3D12CommandList*)s.list};
    ID3D12CommandQueue_ExecuteCommandLists(s.queue, 1, lists);
    at = ++s.ticks;
    ID3D12CommandQueue_Signal(s.queue, s.fence12, at);
    s.used[s.turn] = at;
    ID3D11DeviceContext4_Wait(s.context4, s.fence11, at);
    return 1;
}

// --- For the engine -------------------------------------------------------------

// Forgets the sizes and pictures; the video card stays open for the next ones.
OUT void up_stop(void) {
    if (s.feature) {
        NVSDK_NGX_D3D11_ReleaseFeature(s.feature);
        s.feature = NULL;
    }
    if (s.fsr) {
        finish_queue();
        s.destroy(&s.fsr, NULL);
        s.fsr = NULL;
    }
    for (int k = 0; k < PICTURES; k++) {
        if (k < SHARED) DROP(ID3D12Resource, s.shared[k]);
        DROP(ID3D11Texture2D, s.pictures[k]);
    }
    for (int k = 0; k < 3; k++) DROP(ID3D11ShaderResourceView, s.reads[k]);
    for (int k = 0; k < 2; k++) DROP(ID3D11UnorderedAccessView, s.writes[k]);
    s.kind = 0;
}

// Gets everything ready for pictures of these sizes. Answers 1 and gives three Direct3D 11
// pictures: color, moves with depth, and the one with the result; or 0, and `up_note` tells why.
OUT int up_start(int kind, void* device, int width, int height, int big_width, int big_height, void** pictures) {
    up_stop();
    note[0] = 0;
    if (!device || width < 32 || height < 32 || big_width < width || big_height < height) {
        say("картинка слишком маленькая для апскейлера", 0);
        return 0;
    }
    if (s.device != device) {
        s.device = (ID3D11Device*)device;
        ID3D11Device_GetImmediateContext(s.device, &s.context);
    }
#ifdef CHECK
    kind = 3;
#endif
    s.kind = kind;
    s.width = width;
    s.height = height;
    s.big_width = big_width;
    s.big_height = big_height;
    UINT draw = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    UINT misc = kind == 2 ? D3D11_RESOURCE_MISC_SHARED | D3D11_RESOURCE_MISC_SHARED_NTHANDLE : 0;
    int good = make_picture(COLOR, width, height, DXGI_FORMAT_R16G16B16A16_FLOAT, draw, misc)
        && make_picture(DEPTH, width, height, DXGI_FORMAT_R32_FLOAT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS, misc)
        && make_picture(MOVE, width, height, DXGI_FORMAT_R16G16_FLOAT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS, misc)
        && make_picture(PACKED, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT, draw, 0)
        && make_picture(RESULT, big_width, big_height, DXGI_FORMAT_R16G16B16A16_FLOAT, draw | D3D11_BIND_UNORDERED_ACCESS, misc)
        && make_splitter();
    if (good) good = kind == 1 ? start_dlss() : kind == 2 ? start_fsr() : 1;
    if (kind == 3) say("проверка", 0);
    if (!good) {
        up_stop();
        return 0;
    }
    pictures[0] = s.pictures[COLOR];
    pictures[1] = s.pictures[PACKED];
    pictures[2] = s.pictures[RESULT];
    return 1;
}

// Makes the big picture out of the small ones. Answers 0 when it could not.
OUT int up_run(float jitter_x, float jitter_y, float ms, int fresh, float near_plane, float far_plane, float fov) {
    if (!s.kind) return 0;
    split();
    if (s.kind == 1) {
        NVSDK_NGX_D3D11_DLSS_Eval_Params e;
        memset(&e, 0, sizeof(e));
        e.Feature.pInColor = (ID3D11Resource*)s.pictures[COLOR];
        e.Feature.pInOutput = (ID3D11Resource*)s.pictures[RESULT];
        e.pInDepth = (ID3D11Resource*)s.pictures[DEPTH];
        e.pInMotionVectors = (ID3D11Resource*)s.pictures[MOVE];
        e.InJitterOffsetX = jitter_x;
        e.InJitterOffsetY = jitter_y;
        e.InRenderSubrectDimensions.Width = s.width;
        e.InRenderSubrectDimensions.Height = s.height;
        e.InReset = fresh;
        e.InMVScaleX = (float)s.width;
        e.InMVScaleY = (float)s.height;
        e.InFrameTimeDeltaInMsec = ms;
        NVSDK_NGX_Result r = NGX_D3D11_EVALUATE_DLSS_EXT(s.context, s.feature, s.params, &e);
        if (NVSDK_NGX_FAILED(r)) {
            say("DLSS не справился с кадром", r);
            return 0;
        }
        return 1;
    }
    if (s.kind == 2) return run_fsr(jitter_x, jitter_y, ms, fresh, near_plane, far_plane, fov);
    if (s.kind == 3) {
        // Only for tests: the splitter has drawn everything it got.
        return 1;
    }
    return 0;
}

// Before the video card is closed.
OUT void up_close(void) {
    up_stop();
    if (s.ngx > 0) {
        if (s.params) NVSDK_NGX_D3D11_DestroyParameters(s.params);
        NVSDK_NGX_D3D11_Shutdown1(s.device);
    }
    s.params = NULL;
    s.ngx = 0;
    close_fsr();
    DROP(ID3D11ComputeShader, s.splitter);
    DROP(ID3DDeviceContextState, s.own_state);
    DROP(ID3D11DeviceContext1, s.context1);
    DROP(ID3D11DeviceContext, s.context);
    s.device = NULL;
}
