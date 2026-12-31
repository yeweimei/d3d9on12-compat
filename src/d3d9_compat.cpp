// d3d9on12-compat - per-process D3D9 compatibility shim for legacy fixed-function games.
//
// Place this DLL (renamed to d3d9.dll) next to a 32-bit game executable together
// with a copy of the system 32-bit Direct3D 9 runtime named d3d9_real.dll.
// The shim forwards Direct3DCreate9 / Direct3DCreate9Ex to the real runtime and,
// after a device is created, enables D3D9On12's application compatibility flag
// "AnythingTimes0Equals0" for vertex and pixel shaders by calling the exported
// SetAppCompatData function in the already-loaded d3d9on12.dll.
//
// The change is process-local: no registry, system files or drivers are modified.
// If d3d9on12.dll is not loaded (e.g. a native D3D9 driver is in use), the shim
// only forwards calls and does nothing.
//
// SPDX-License-Identifier: MIT
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <cstdlib>
#include <cstring>

namespace {

typedef IDirect3D9* (WINAPI *PFN_Direct3DCreate9)(UINT);
typedef HRESULT (WINAPI *PFN_Direct3DCreate9Ex)(UINT, IDirect3D9Ex**);
typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateDevice)(
    IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateDeviceEx)(
    IDirect3D9Ex*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, D3DDISPLAYMODEEX*, IDirect3DDevice9Ex**);
typedef void (APIENTRY *PFN_SetAppCompatData)(const void*);

// D3D9ON12_APP_COMPAT_INFO from microsoft/D3D9On12 interface/d3d9on12ddi.h
struct CompatInfo
{
    DWORD AnythingTimes0Equals0ShaderMask;
    DWORD PSOCacheTrimLimitSize;
    DWORD PSOCacheTrimLimitAge;
    DWORD MaxAllocatedUploadHeapSpacePerCommandList;
    DWORD MaxSRVHeapSize;
    DWORD BufferPoolTrimThreshold;
    DWORD DisableIntzDSVFix;
};

const DWORD kPixelShaderMask = 0x1;
const DWORD kVertexShaderMask = 0x2;
const DWORD kDefaultCompatMask = kPixelShaderMask | kVertexShaderMask;

HMODULE g_proxyModule = nullptr;
HMODULE g_realModule = nullptr;
PFN_Direct3DCreate9 g_realCreate9 = nullptr;
PFN_Direct3DCreate9Ex g_realCreate9Ex = nullptr;
PFN_CreateDevice g_realCreateDevice = nullptr;
PFN_CreateDeviceEx g_realCreateDeviceEx = nullptr;

DWORD GetCompatMask()
{
    wchar_t value[32];
    DWORD length = GetEnvironmentVariableW(L"D3D9ON12_COMPAT_MASK", value, _countof(value));
    if (length == 0 || length >= _countof(value)) return kDefaultCompatMask;
    wchar_t* end = nullptr;
    unsigned long parsed = wcstoul(value, &end, 0);
    if (end == value || parsed == 0 || parsed > (kPixelShaderMask | kVertexShaderMask))
        return kDefaultCompatMask;
    return static_cast<DWORD>(parsed);
}

void ApplyD3D9On12Compat()
{
    HMODULE on12 = GetModuleHandleW(L"d3d9on12.dll");
    if (!on12) return;
    PFN_SetAppCompatData setCompat =
        reinterpret_cast<PFN_SetAppCompatData>(GetProcAddress(on12, "SetAppCompatData"));
    if (!setCompat) return;

    CompatInfo info;
    info.AnythingTimes0Equals0ShaderMask = GetCompatMask();
    info.PSOCacheTrimLimitSize = MAXDWORD;
    info.PSOCacheTrimLimitAge = MAXDWORD;
    info.MaxAllocatedUploadHeapSpacePerCommandList = MAXDWORD;
    info.MaxSRVHeapSize = MAXDWORD;
    info.BufferPoolTrimThreshold = MAXDWORD;
    info.DisableIntzDSVFix = 0;
    setCompat(&info);
}

HRESULT STDMETHODCALLTYPE Hook_CreateDevice(
    IDirect3D9* self, UINT adapter, D3DDEVTYPE type, HWND hwnd, DWORD flags,
    D3DPRESENT_PARAMETERS* present, IDirect3DDevice9** out)
{
    HRESULT hr = g_realCreateDevice(self, adapter, type, hwnd, flags, present, out);
    if (SUCCEEDED(hr)) ApplyD3D9On12Compat();
    return hr;
}

HRESULT STDMETHODCALLTYPE Hook_CreateDeviceEx(
    IDirect3D9Ex* self, UINT adapter, D3DDEVTYPE type, HWND hwnd, DWORD flags,
    D3DPRESENT_PARAMETERS* present, D3DDISPLAYMODEEX* mode, IDirect3DDevice9Ex** out)
{
    HRESULT hr = g_realCreateDeviceEx(self, adapter, type, hwnd, flags, present, mode, out);
    if (SUCCEEDED(hr)) ApplyD3D9On12Compat();
    return hr;
}

void HookD3D9Object(IDirect3D9* d3d, bool isEx)
{
    if (!d3d) return;
    void** vt = *reinterpret_cast<void***>(d3d);
    if (!vt) return;

    const int createDeviceIndex = 16;
    const int createDeviceExIndex = 21;
    if (vt[createDeviceIndex] == reinterpret_cast<void*>(&Hook_CreateDevice) &&
        (!isEx || vt[createDeviceExIndex] == reinterpret_cast<void*>(&Hook_CreateDeviceEx)))
        return;

    g_realCreateDevice = reinterpret_cast<PFN_CreateDevice>(vt[createDeviceIndex]);
    DWORD oldProtect = 0;
    const size_t count = isEx ? 6 : 1;
    if (!VirtualProtect(&vt[createDeviceIndex], sizeof(void*) * count, PAGE_EXECUTE_READWRITE, &oldProtect))
        return;
    vt[createDeviceIndex] = reinterpret_cast<void*>(&Hook_CreateDevice);
    if (isEx)
    {
        g_realCreateDeviceEx = reinterpret_cast<PFN_CreateDeviceEx>(vt[createDeviceExIndex]);
        vt[createDeviceExIndex] = reinterpret_cast<void*>(&Hook_CreateDeviceEx);
    }
    VirtualProtect(&vt[createDeviceIndex], sizeof(void*) * count, oldProtect, &oldProtect);
}

bool EnsureRealD3D9()
{
    if (g_realCreate9) return true;
    wchar_t path[MAX_PATH * 4];
    DWORD length = GetModuleFileNameW(g_proxyModule, path, _countof(path));
    if (length == 0 || length >= _countof(path)) return false;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return false;
    wcscpy_s(slash + 1, _countof(path) - (slash + 1 - path), L"d3d9_real.dll");
    g_realModule = LoadLibraryW(path);
    if (!g_realModule) g_realModule = LoadLibraryW(L"d3d9_real.dll");
    if (!g_realModule) return false;
    g_realCreate9 = reinterpret_cast<PFN_Direct3DCreate9>(GetProcAddress(g_realModule, "Direct3DCreate9"));
    g_realCreate9Ex = reinterpret_cast<PFN_Direct3DCreate9Ex>(GetProcAddress(g_realModule, "Direct3DCreate9Ex"));
    return g_realCreate9 != nullptr;
}

} // namespace

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_proxyModule = instance;
        DisableThreadLibraryCalls(instance);
    }
    return TRUE;
}

extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT sdk)
{
    if (!EnsureRealD3D9()) return nullptr;
    IDirect3D9* object = g_realCreate9(sdk);
    HookD3D9Object(object, false);
    return object;
}

extern "C" HRESULT WINAPI Direct3DCreate9Ex(UINT sdk, IDirect3D9Ex** out)
{
    if (!out) return E_INVALIDARG;
    *out = nullptr;
    if (!EnsureRealD3D9() || !g_realCreate9Ex) return E_FAIL;
    HRESULT hr = g_realCreate9Ex(sdk, out);
    if (SUCCEEDED(hr) && *out) HookD3D9Object(*out, true);
    return hr;
}

extern "C" INT WINAPI D3DPERF_BeginEvent(D3DCOLOR color, LPCWSTR name)
{
    typedef INT (WINAPI *PFN)(D3DCOLOR, LPCWSTR);
    if (!EnsureRealD3D9()) return -1;
    static PFN fn = reinterpret_cast<PFN>(GetProcAddress(g_realModule, "D3DPERF_BeginEvent"));
    return fn ? fn(color, name) : -1;
}

extern "C" INT WINAPI D3DPERF_EndEvent()
{
    typedef INT (WINAPI *PFN)();
    if (!EnsureRealD3D9()) return -1;
    static PFN fn = reinterpret_cast<PFN>(GetProcAddress(g_realModule, "D3DPERF_EndEvent"));
    return fn ? fn() : -1;
}
