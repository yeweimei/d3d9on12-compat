Adding the rest of the report, since my initial post was cut off after the Environment section:

### Symptoms
With default graphics settings, entering indoor locations (e.g. 乐宅·偃甲房 or 鸿瑞浴室) renders only the top strip of the ceiling/beams and the rest of the scene black. HUD and name labels still render. The dragon statue / rockery in Chang'an also shows white silhouette cards and rectangular white panels around its edges. Screenshots:

- Before/after comparison: https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/comparison.jpg
- Before interior: https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/before-room.jpg
- After interior: https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/after-room.jpg
- Before statue edges: https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/before-statue.jpg
- After statue edges: https://github.com/yeweimei/d3d9on12-compat/releases/download/v1.0.0/after-statue.jpg

A separate observation: the teahouse stage screens were missing and thin white horizontal lines appeared at the same time; lowering in-game Environment Occlusion (SSAO) from Ultra to Medium restored those screens on this machine. HDR, DOF, shadows etc. were left at their original values. This may be a separate effect issue, but the indoor black screen and statue artifacts are fixed by the shim below.

### What I found
- The game's D3D9 renderer uses the **fixed-function pipeline**: instrumenting the `IDirect3DDevice9` vtable (BeginScene/EndScene/Present were called) showed **no** calls to `CreateVertexShader`, `CreatePixelShader`, `SetVertexShader` or `QueryInterface`. So hooking public shader creation does not catch the translated fixed-function shaders.
- This is not specific to Adreno: DXVK upstream has a related float-emulation fix for GuJian 2 (doitsujin/dxvk#3838 / PR #3839). On this machine, forcing dgVoodoo2's D3D12 backend reproduced the same black room.
- Clearing/rebuilding the game's `D3DSCache` did **not** fix the room. Restoring the old cache while using the shim still renders correctly.
- D3D9On12 already provides `SetAppCompatData` and `AnythingTimes0Equals0ShaderMask`. Calling it after device creation with mask `D3D9ON12_PIXEL_SHADER_MASK | D3D9ON12_VERTEX_SHADER_MASK` (3) makes the indoor room render completely and removes the white statue-edge artifacts.

### Local workaround / evidence
I packaged the per-process shim (a local x86 `d3d9.dll` proxy forwarding to `d3d9_real.dll` and calling `SetAppCompatData` in the loaded `d3d9on12.dll`) with before/after screenshots and install/uninstall scripts here:

https://github.com/yeweimei/d3d9on12-compat (release v1.0.0)

The shim does not modify system files, registry, driver or the game EXE, and its prebuilt binary passed the GuJian 2 indoor test. It is a local workaround only.

### Request
Could GuJian 2 (`GuJian2.exe`, Steam 570770) be considered for an official per-game app-compat entry that enables `AnythingTimes0Equals0` for pixel and vertex shaders on affected configurations? In #98 a collaborator mentioned doing "a proper app compat fix that only applies to this game" after diagnosing with that flag, which is exactly what I'm hoping to request here. If an app-compat entry or a code change in this repository is preferred, please let me know the right channel; I'm happy to provide more details or test a build.

Thanks!
