# d3d9on12-compat

A tiny per-process **32-bit Direct3D 9 compatibility shim** for legacy Windows games whose rendering is translated through Microsoft's **D3D9On12** layer (e.g. Windows 11 ARM64 devices with Qualcomm Adreno graphics).

It enables D3D9On12's existing application-compatibility flag **`AnythingTimes0Equals0`** for vertex and pixel shaders by calling the exported `SetAppCompatData` entry point of the already-loaded `d3d9on12.dll`. No system files, drivers, registry keys, or game executables are modified.

**Upstream tracking:**

- [microsoft/D3D9On12#123](https://github.com/microsoft/D3D9On12/issues/123) — request for an official per-game app-compat entry for GuJian 2 (open / Backlog).
- [Linaro/works-on-woa#440](https://github.com/Linaro/works-on-woa/pull/440) — Windows on Arm compatibility catalog entry for GuJian 2 (open).
- [elishacloud/dxwrapper#637](https://github.com/elishacloud/dxwrapper/issues/637) — feature request for an optional D3D9On12 app-compat flag (open).

## Background

On a Snapdragon X2 Elite Extreme / Adreno X2-90 machine running Windows 11 Pro Insider Preview (build 26320), Steam **GuJian 2** (`古剑奇谭2`, AppID 570770) had severe rendering defects under D3D9On12: black interiors, white silhouette cards/rectangles around dragon statues, missing teahouse stage screens. 

Findings:

- The renderer uses the **D3D9 fixed-function pipeline**. Hooking `IDirect3DDevice9::CreateVertexShader`, `CreatePixelShader`, `SetVertexShader` and `QueryInterface` produced no calls; only `BeginScene` / `EndScene` / `Present` were used.
- DXVK has a related float-emulation fix for GuJian 2 ([doitsujin/dxvk#3838](https://github.com/doitsujin/dxvk/issues/3838), [doitsujin/dxvk#3839](https://github.com/doitsujin/dxvk/pull/3839)); forcing dgVoodoo2 D3D12 reproduced the black room. Clearing `D3DSCache` did not help.
- D3D9On12 already ships `AnythingTimes0Equals0` in its shader converter and a `SetAppCompatData` export. Enabling it for vertex + pixel shaders fixes the black interiors and statue-edge artifacts.

This is equivalent to setting the global diagnostic key `HKLM\Software\Microsoft\Direct3D\Direct3D9on12\AnythingTimes0Equals0 = 1`, but scoped to the game process and without requiring administrator rights. Microsoft maintainers previously suggested that key as a diagnostic and indicated a per-game app-compat entry is the proper solution (`microsoft/D3D9On12#98`).

## Results (GuJian 2, Windows 11 ARM64)

![Before/after comparison](https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/comparison.jpg)

Top row: black indoor workshop → fully rendered. Bottom row: missing stage screens → screens visible after setting in-game **Environment Occlusion / SSAO** from Ultra to Medium.

More screenshots are attached to [release v1.0.0](https://github.com/yeweimei/d3d9on12-compat/releases/tag/v1.0.0): `before-room.jpg`, `after-room.jpg`, `before-stage.jpg`, `after-stage.jpg`, `before-statue.jpg`, `after-statue.jpg`.

> GuJian 2 note: the shim fixes the NaN/fixed-function problems (indoor black screens and statue artifacts). On this Adreno setup the stage screens additionally need `ssao=2` (Medium) in `%LOCALAPPDATA%\Aurogon\GuJian2\GujianConfig.ini`; HDR, DOF, shadows and resolution stay at their original values. The shim itself does not edit game config.

## How it works

`bin/x86/d3d9.dll` is a 32-bit proxy DLL placed beside the game executable:

1. Loads the real 32-bit Direct3D 9 runtime copied as `d3d9_real.dll`; forwards `Direct3DCreate9` / `Direct3DCreate9Ex` and `D3DPERF_*` markers.
2. Hooks `IDirect3D9::CreateDevice` / `CreateDeviceEx`.
3. After device creation, finds the loaded `d3d9on12.dll`, resolves `SetAppCompatData`, and calls it with `AnythingTimes0Equals0ShaderMask = 3` (`D3D9ON12_PIXEL_SHADER_MASK | D3D9ON12_VERTEX_SHADER_MASK`), other fields at D3D9On12 defaults.
4. If `d3d9on12.dll` / `SetAppCompatData` is absent (native D3D9 driver), the shim only forwards calls.

Process-local only. No system files, registry or game EXE are modified. `D3DSCache` does **not** need clearing. `D3D9ON12_COMPAT_MASK` (1/2/3) can override the mask; default 3.

## Install

Requirements: 32-bit x86 D3D9 game on Windows 10/11 where D3D9On12 is active, and the game loads `d3d9.dll` from its own directory.

Download [release v1.0.0](https://github.com/yeweimei/d3d9on12-compat/releases/tag/v1.0.0) (`d3d9on12-compat-x86.zip`), extract it, then either run `install.ps1 -GameDir "C:\Path\To\Game"` or copy manually:

1. Close the game.
2. Copy `bin/x86/d3d9.dll` into the game's executable directory.
3. Copy `C:\Windows\SysWOW64\d3d9.dll` into the same directory as `d3d9_real.dll`.
4. Launch the game.

Undo with `uninstall.ps1 -GameDir "C:\Path\To\Game"`. The installer backs up existing `d3d9.dll` / `d3d9_real.dll` under `%LOCALAPPDATA%\d3d9on12-compat\`.

## Scope and limitations

- **32-bit x86 only**; 64-bit games need an x64 build. Never replace the system DLL under `Windows\SysWOW64`.
- **Per process**; only the process loading this local `d3d9.dll` is affected.
- **Windows D3D9On12 path only**; remove other `d3d9.dll` wrappers (DXVK, dgVoodoo, etc.) before using it.
- **Not a universal game fix**: changes floating-point semantics for every shader in the process. Test per game; avoid anti-cheat/online games unless allowed.
- Not a Microsoft component; may be overwritten by game verification/updates or launchers that place their own `d3d9.dll`.

## Build

Requires Visual Studio Build Tools with the x86 C++ toolset (tested MSVC 14.44): run `build.bat`, output `bin/x86/d3d9.dll`.

Prebuilt binary SHA-256: `DCAD224F6F5C5D3E13C1809D72B595AE574ABFF2EBE8CF33B445D61152DFCA9B`

## References

- Upstream issue for an official app-compat entry: <https://github.com/microsoft/D3D9On12/issues/123>
- Windows on Arm compatibility catalog PR: <https://github.com/Linaro/works-on-woa/pull/440>
- DxWrapper feature request: <https://github.com/elishacloud/dxwrapper/issues/637>
- Microsoft D3D9On12: <https://github.com/microsoft/D3D9On12>
- Related D3D9On12 per-game app-compat discussion: <https://github.com/microsoft/D3D9On12/issues/98>
- DXVK GuJian 2 float fix: <https://github.com/doitsujin/dxvk/pull/3839>

## License

MIT. Independent of Microsoft, Valve, Aurogon and the DXVK authors.
