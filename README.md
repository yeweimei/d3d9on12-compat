# d3d9on12-compat

A tiny per-process **32-bit Direct3D 9 compatibility shim** for legacy Windows games whose rendering is translated through Microsoft's **D3D9On12** layer (for example Windows 11 ARM64 devices with Qualcomm Adreno graphics).

It enables D3D9On12's existing application-compatibility flag **`AnythingTimes0Equals0`** for both vertex and pixel shaders by calling the exported `SetAppCompatData` entry point of the already-loaded `d3d9on12.dll`. No system files, drivers, registry keys, or game executables are modified.

## Background

On a Snapdragon X2 Elite Extreme / Adreno X2-90 machine running Windows 11 Pro Insider Preview (build 26320), Steam **GuJian 2** (`古剑奇谭2`, AppID 570770) had severe rendering defects under D3D9On12:

- interiors rendered only the top strip; the rest of the room was black;
- dragon statues and rockeries had white silhouette cards and rectangular white panels;
- the three stage screens around the teahouse stage were missing, with thin white horizontal lines.

What we found while investigating this game:

- The renderer uses the **D3D9 fixed-function pipeline**. Hooking `IDirect3DDevice9::CreateVertexShader`, `CreatePixelShader`, `SetVertexShader` and `QueryInterface` on the game's device produced no calls; only `BeginScene` / `EndScene` / `Present` were used.
- DXVK already has a related float-emulation fix for GuJian 2 ([doitsujin/dxvk#3838](https://github.com/doitsujin/dxvk/issues/3838), [doitsujin/dxvk#3839](https://github.com/doitsujin/dxvk/pull/3839)), so the problem is a floating-point/precision semantic mismatch rather than a vendor-specific GPU bug.
- Forcing dgVoodoo2's D3D12 backend reproduced the same black room, and clearing/rebuilding `D3DSCache` did not help.
- D3D9On12 already ships an `AnythingTimes0Equals0` option in its shader converter and a `SetAppCompatData` export. Enabling its mask for vertex + pixel shaders makes the legacy fixed-function shaders behave like the old hardware path: indoor scenes render completely, and the white halo/card artifacts around the statues disappear.

The fix is equivalent to setting the global D3D9On12 diagnostic key below, but scoped to the game process and without requiring administrator rights:

```
HKLM\Software\Microsoft\Direct3D\Direct3D9on12
    AnythingTimes0Equals0 = 1
```

Microsoft's D3D9On12 maintainers have previously suggested that registry key as a diagnostic and indicated that the proper solution is a per-game app-compat entry (`microsoft/D3D9On12#98`). This repository is the local workaround and evidence package until such an official entry exists; an upstream issue has been filed with the maintainers (see the issue list / commit history for the link).

## Before / after (GuJian 2, Windows 11 ARM64)

![Before/after comparison](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/comparison.jpg)

Top row: black interior → fully rendered indoor workshop. Bottom row: missing stage screens → screens visible after setting in-game **Environment Occlusion / SSAO** from *Ultra* to *Medium*.

Individual screenshots:

| Before | After |
| --- | --- |
| ![black room](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/before-room.jpg) | ![fixed room](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/after-room.jpg) |
| ![missing screens](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/before-stage.jpg) | ![screens restored](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/after-stage.jpg) |
| ![statue artifacts](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/before-statue.jpg) | ![statue fixed](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/after-statue.jpg) |

> GuJian 2 note: the shim fixes the NaN/fixed-function problems (black interiors and statue artifacts). The stage screens on this specific Adreno/D3D9On12 setup additionally require setting `ssao=2` (Medium) in `%LOCALAPPDATA%\Aurogon\GuJian2\GujianConfig.ini`; HDR, depth of field, shadows and resolution can stay at their original values. The shim itself does not edit game configuration.

## How it works

`bin/x86/d3d9.dll` is a 32-bit proxy DLL placed beside the game executable:

1. It loads the real 32-bit Direct3D 9 runtime, copied from the system as `d3d9_real.dll`, and forwards `Direct3DCreate9` / `Direct3DCreate9Ex` (plus `D3DPERF_*` markers).
2. It hooks `IDirect3D9::CreateDevice` (and `CreateDeviceEx`) for the returned interface.
3. After device creation succeeds, it locates the loaded `d3d9on12.dll` via `GetModuleHandleW`, resolves `SetAppCompatData`, and calls it with `AnythingTimes0Equals0ShaderMask = 3` (`D3D9ON12_PIXEL_SHADER_MASK | D3D9ON12_VERTEX_SHADER_MASK`), leaving the other fields at D3D9On12 defaults.
4. If `d3d9on12.dll` or `SetAppCompatData` is not present (for example, a native D3D9 driver is in use), the shim simply forwards calls and changes nothing.

All changes are process-local. The real `d3d9.dll`, system files and registry are untouched. The game executable is not modified. `D3DSCache` does **not** need to be cleared; restoring the old cache and running with the shim still renders correctly.

`D3D9ON12_COMPAT_MASK` can override the mask (1 = pixel only, 2 = vertex only, 3 = both; default 3).

## Install

Requirements: 32-bit (x86) D3D9 game on Windows 10/11 where D3D9On12 is active (`d3d9on12.dll` loaded in the game process), and the game reads `d3d9.dll` from its own directory.

Download the prebuilt package from [Releases](https://github.com/yeweimei/d3d9on12-compat/releases/latest) (`d3d9on12-compat-x86.zip`), extract it, and either use `install.ps1` or copy `bin/x86/d3d9.dll` manually. The release also contains the before/after screenshots used above.

Manual:

1. Close the game.
2. Copy `bin/x86/d3d9.dll` into the game's executable directory.
3. Copy `C:\Windows\SysWOW64\d3d9.dll` into the same directory and name it `d3d9_real.dll`.
4. Start the game.

PowerShell (from an extracted release or a local build):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\install.ps1 -GameDir "C:\Path\To\Game"
```

`install.ps1` backs up any existing `d3d9.dll` / `d3d9_real.dll` under `%LOCALAPPDATA%\d3d9on12-compat\` and writes `.d3d9on12-compat.json` in the game directory. Undo with:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\uninstall.ps1 -GameDir "C:\Path\To\Game"
```

Always use a full system copy of the *32-bit* d3d9 runtime for `d3d9_real.dll`; do not rename the shim itself to `d3d9_real.dll`, and do not replace the system DLL under `Windows\SysWOW64`.

## Scope and limitations

- **32-bit x86 only.** The shipped DLL is built for x86; 64-bit games would need a separate x64 build. Do not use it as a system-wide replacement.
- **Per process.** It only affects the process that loads this local `d3d9.dll` (and processes inheriting that directory's DLL search order). Other games are unaffected.
- **Windows D3D9On12 path only.** If the game uses a native D3D9 driver or another wrapper (DXVK, dgVoodoo, etc.), this shim is either a no-op or conflicts with the existing wrapper. Remove other `d3d9.dll` wrappers before installing.
- **Not a universal game fix.** Enabling `AnythingTimes0Equals0` changes floating-point semantics for every shader in the process. It helps games that rely on old `inf * 0 = 0` behavior, but a game that relies on IEEE NaN propagation could behave differently. Test per game; do not use with anti-cheat/online games without checking their rules.
- No official Windows app-compat entry is required for local use, but the shim is not a Microsoft component and will be overwritten if the game is verified/reinstalled or a launcher places its own `d3d9.dll` there.

## Build

Requires Visual Studio Build Tools with the x86 C++ toolset (tested with MSVC 14.44). From a normal command prompt:

```bat
build.bat
```

Output: `bin/x86/d3d9.dll`.

## Repository layout

```
src/d3d9_compat.cpp      proxy + SetAppCompatData call (MIT)
src/d3d9_compat.def      exports
bin/x86/d3d9.dll         build output; prebuilt copy is in Releases
build.bat                MSVC x86 build
install.ps1/uninstall.ps1
docs/                    source images; published in Releases
LICENSE                  MIT
```

Prebuilt binary SHA-256: `DCAD224F6F5C5D3E13C1809D72B595AE574ABFF2EBE8CF33B445D61152DFCA9B`

## References

- Microsoft D3D9On12 source and app-compat interface: <https://github.com/microsoft/D3D9On12>
- D3D9On12 diagnostic registry key / per-game app-compat discussion: <https://github.com/microsoft/D3D9On12/issues/98>
- DXVK GuJian 2 float fix: <https://github.com/doitsujin/dxvk/pull/3839>

## License

MIT. This project is independent of Microsoft, Valve, Aurogon and the DXVK authors.
