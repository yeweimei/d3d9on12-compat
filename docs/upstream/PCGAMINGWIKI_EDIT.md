# PCGamingWiki edit suggestion for GuJian 2

Page: https://www.pcgamingwiki.com/wiki/GuJian_2
Edit page: https://www.pcgamingwiki.com/w/index.php?title=GuJian_2&action=edit

A PCGamingWiki account is required. The page's current `==Issues fixed==` section has only the touchscreen/mouse entry. Insert the following subsection **before** `===Game stuck at blackscreen on touchscreen devices like Surface Pro series===`:

```wikitext
===Black interiors and missing geometry on Windows on Arm===
{{ii}} On Windows 11 ARM64 devices using D3D9On12, indoor scenes can render mostly black. The Environment Occlusion (SSAO) Ultra setting can also make the teahouse stage screens disappear, and alpha-tested statue edges can show white cards.
{{Fixbox|description=Use d3d9on12-compat|ref=<ref>{{Refcheck|user=yeweimei|date=2027-01-01|comment=Tested with Steam v1.5.2.0 on Snapdragon X2 Elite Extreme / Adreno X2-90, Windows 11 build 26320. Before/after screenshots are in the linked v1.0.0 release.}}</ref>|fix=
# Download [https://github.com/yeweimei/d3d9on12-compat/releases/tag/v1.0.0 d3d9on12-compat v1.0.0].
# Copy <code>bin\x86\d3d9.dll</code> into <code>{{P|game}}\Bin</code>.
# Copy <code>C:\Windows\SysWOW64\d3d9.dll</code> into the same folder and name it <code>d3d9_real.dll</code>.
# In the game's graphics settings, set '''Environment Occlusion''' to '''Medium''' (or set <code>ssao=2</code> in <code>GujianConfig.ini</code>).
# Launch the game. To undo, delete both copied DLL files and restore the original setting.
}}
{{ii}} The local shim enables D3D9On12's <code>AnythingTimes0Equals0</code> compatibility flag for this process; it does not modify system files. An official per-game app-compat entry has been requested at [https://github.com/microsoft/D3D9On12/issues/123 microsoft/D3D9On12#123].
```

## Edit summary suggestion

`Add Windows on Arm D3D9On12 black-screen/missing-geometry fix (verified on Snapdragon X2 Elite; source: open-source d3d9on12-compat, upstream request microsoft/D3D9On12#123)`

## Notes

- This is the reporter's own open-source project; mention that if asked, and keep the edit factual and minimal.
- Review the preview before saving; PCGamingWiki templates can change. If `{{Refcheck}}` is not accepted in this context, use a plain `<ref>[https://github.com/yeweimei/d3d9on12-compat/releases/tag/v1.0.0 d3d9on12-compat v1.0.0 release — before/after evidence]</ref>`.
- Do not remove the existing touchscreen/mouse entry.
- If the community objects to linking a new project, ask on the article talk page or leave the technical note without the external link.
