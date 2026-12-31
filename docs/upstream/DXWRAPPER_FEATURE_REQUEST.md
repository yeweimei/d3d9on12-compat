# Feature request for elishacloud/dxwrapper

Submitted: https://github.com/elishacloud/dxwrapper/issues/637

- Status: open (no comments or reviews at the last check).
- Request: make the D3D9On12 `AnythingTimes0Equals0` app-compat flag an optional, disabled-by-default DxWrapper setting and call it after D3D9On12 device creation. The issue offers to prepare and test a DxWrapper PR if the maintainer is interested.

## Title

Add optional D3D9On12 app-compat flag (AnythingTimes0Equals0) for legacy fixed-function games

## Body

Hi Elisha,

DxWrapper already supports routing Direct3D 9 to Direct3D 12 through `D3d9on12`. I would like to propose an optional compatibility setting for games that hit D3D9On12's floating-point app-compat issue.

### Background

On Windows 11 ARM64 (Snapdragon X2 Elite Extreme / Adreno X2-90, build 26320), Steam **GuJian 2** (AppID 570770, 32-bit D3D9) renders indoor scenes mostly black and produces white/missing alpha-tested geometry around statues. The game uses the D3D9 fixed-function pipeline (instrumenting `CreateVertexShader` / `CreatePixelShader` / `SetVertexShader` showed no public shader calls). D3D9On12 already ships an `AnythingTimes0Equals0` application-compat flag; calling `SetAppCompatData` with `AnythingTimes0Equals0ShaderMask = 3` after device creation fixes the indoor scenes and statue edges. Clearing `D3DSCache` did not matter.

More details and before/after evidence: https://github.com/yeweimei/d3d9on12-compat (v1.0.0). Upstream request for an official per-game app-compat entry: https://github.com/microsoft/D3D9On12/issues/123 (same diagnostic suggested in microsoft/D3D9On12#98).

I currently ship a standalone local `d3d9.dll` proxy, but it conflicts with DxWrapper's own d3d9 stub, so it cannot be combined with DxWrapper's other fixes. DxWrapper is the much better home for this.

### Proposal

Add a new optional INI setting, disabled by default, for example:

```ini
D3d9on12AnythingTimes0Equals0 = 0
```

or a more general `D3d9on12CompatFlags`. When enabled together with `D3d9on12 = 1`:

1. After DxWrapper's `Direct3DCreate9On12` / `Direct3DCreate9On12Ex` path successfully creates a D3D9 / D3D9Ex device (or after `CreateDevice` returns on that interface), locate the loaded `d3d9on12.dll` via `GetModuleHandleW`.
2. Resolve `SetAppCompatData` and call it with the `D3D9ON12_APP_COMPAT_INFO` layout from `interface/d3d9on12ddi.h`, setting `AnythingTimes0Equals0ShaderMask = D3D9ON12_PIXEL_SHADER_MASK | D3D9ON12_VERTEX_SHADER_MASK` (3) and keeping the other fields at defaults (`MAXDWORD`, `MAXDWORD`, `MAXDWORD`, `MAXDWORD`, `MAXDWORD`, `0`).
3. If `d3d9on12.dll` or the export is absent, do nothing (native D3D9 path unaffected).

Relevant DxWrapper touch points I found while looking at the source: `d3d9/d3d9.cpp` (the `Direct3DCreate9On12(Ex)` redirects around lines 303/388 and the wrapper entry points around 423/474), `Settings/Settings.h` / `Settings/Settings.cpp` (`D3d9on12` config plumbing) and `Settings/AllSettings.ini` / `Settings/Settings.ini`.

### Why it could help others

Any legacy D3D9 game that relies on old `inf * 0 = 0` behavior and is run through D3D9On12 could use the same toggle. It is process-local, requires no admin rights, registry edits or driver changes. The standalone shim source is MIT licensed (~230 lines C++) and I would be happy to prepare and test a DxWrapper PR if you think the option fits the project. I have the test game and hardware here to verify the result.

Thanks for reading!
