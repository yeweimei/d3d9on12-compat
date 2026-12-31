# PR for Linaro/works-on-woa

The branch is already pushed to the fork:

- Compare / open PR: https://github.com/Linaro/works-on-woa/compare/staging...yeweimei:add-gujian2?expand=1
- Fork branch: `yeweimei/works-on-woa:add-gujian2` (commit `0b8317de67d1908a0dc1fefb8a2d7f34861926eb`)
- Changed file: `src/data/content/projects.json` (one new entry, 20 lines added)

The GitHub token available inside DSH could create the branch but not open a PR against the third-party repository (HTTP 403), so the final "Create pull request" click needs to be done in the browser.

## PR title

Add GuJian 2 compatibility entry (Windows 11 ARM64 / D3D9On12 fix)

## PR body

Adds **GuJian 2** (Steam AppID 570770) to the compatibility catalog as a community-validated game entry.

### Verification
- Device: Snapdragon X2 Elite Extreme / Qualcomm Adreno X2-90, Windows 11 Pro Insider Preview build 26320 (ARM64), GPU driver 32.0.187.1.
- Game: Steam v1.5.2.0 (build 26634), 32-bit x86 running under emulation.
- Out of the box, D3D9On12 renders indoor scenes mostly black and produces white/missing alpha-tested geometry around statues. With the community [d3d9on12-compat](https://github.com/yeweimei/d3d9on12-compat) v1.0.0 shim (enables D3D9On12 `AnythingTimes0Equals0` for VS+PS), the indoor workshop and statue edges render correctly. Setting in-game Environment Occlusion/SSAO to Medium also restores the missing teahouse stage screens.
- Evidence: before/after screenshots in the v1.0.0 release; upstream request for official per-game app-compat: https://github.com/microsoft/D3D9On12/issues/123

### Data change
- Adds one entry (`slug: gujian2`, `type: game`, `compatibility: yes`, `emulationType: emulation`, `validation: [community]`, `shouldShowNotes: true`) with detailed caveat/workaround notes.
- JSON parsed successfully, required fields present, no duplicate slug. Full site build was not run locally.

Happy to adjust wording/category or provide more test details.
