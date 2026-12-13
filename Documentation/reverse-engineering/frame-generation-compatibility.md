# External frame-generation package: bounded compatibility review

Reviewed 2026-12-13: the user-supplied "Anno1800 FrameGeneration" package, declared version 1.1.4, author xGERxSpiderx. This is a read-only package/PE and host-source comparison, not a closed audit of the external renderer, a game installation or a combined runtime test. Current status: **the documented loader filenames can coexist; runtime compatibility is not established**.

## Exact inputs and provenance

The [input manifest](../reference/frame-generation-compatibility-20261213.json) records all 24 supplied files and the inspected NativeModBase source hashes. Local lookup uses optional `sources.frameGeneration` in ignored local.json; the foreign package is not bundled or published here. No verified public source repository for this exact package was identified. The foreign README's advertised performance, graphics quality and compatibility are author claims, not independently repeated measurements.

| Native file | Bytes | SHA-256 |
| --- | --- | --- |
| Bin/Win64/dxgi.dll | 411648 | b7bbf362fe1bca3ec6e3154a95d97f8813e8f8d061763c5ce4390defd46647e1 |
| Bin/Win64/anno_fg.addon64 | 595968 | 8f3ef179faa8de59397fbd01e134b1633cfca45044a18eb413e6c9cadd672e7a |

Both PE images are AMD64. The distribution also contains three AMD FidelityFX DLLs, an INI and an ordinary data mod. The INI initially has FrameGeneration=0 and Ultrahoch31=1: switching frame generation off alone does not remove every external graphics intervention.

## What the bounded comparison establishes

| Boundary | Observation and consequence |
| --- | --- |
| Loader filenames | The package supplies dxgi.dll, not version.dll. NativeModBase's documented ASI bootstrap uses Ultimate ASI Loader as version.dll and scripts/NativeModBase.asi. There is no same-file replacement between these two documented routes. Different filenames alone do not prove initialization/lifecycle compatibility. |
| Foreign graphics interception | dxgi.dll exports CreateDXGIFactory/1/2 plus ReShade-compatible registration exports; its addon exports NAME and DESCRIPTION. Static analysis of direct imported VirtualProtect call sites found vtable-slot writes and a d3d12.dll export-table replacement. The package is a native graphics interceptor, not just its XML companion. |
| Host interception | Current Base providers hook audited target eligibility/strength/danger, combat transitions/targeting and notifications. The optional legacy hooks are game modloader/notification functions, not Windows LoadLibrary hooks. No current Base provider intercepts DXGI factory, D3D12 device, swapchain or Present. This creates no identified direct conflict with the observed graphics write sites. |
| Data companion | The inspected assets.xml edits GUID 500513's Options Upscaling combobox entries; language files supply labels. NativeFixes has no XML/Lua bootstrap or corresponding menu patch. Other graphics/UI mods may still conflict with those data changes. |
| DirectX and builds | The package requires DirectX 12 according to its README. Base only accepts its recorded exact Ubisoft/Steam executable hashes and checks loaded dependency bytes. The external package's support for both exact profiles was not established by this inspection. |

The finite direct-protection-call inventory contains 20 VirtualProtect call sites in dxgi.dll (18 calls paired around eight-byte slot writes and two around a four-byte export entry) and 14 in anno_fg.addon64 (paired around eight-byte slot writes). In dxgi.dll, the branch at RVA 0xB240 selects the export cell; RVA 0xB2B3 builds an FF25 absolute gateway, RVA 0xB2F8 changes protection and RVA 0xB305 stores the four-byte relative export target, followed by protection restoration at 0xB315. These are RVAs in the exact foreign dxgi.dll above, not Anno1800.exe patch addresses.

This inventory does **not** exclude other indirect/dynamically resolved writes, unprotected writable-memory operations, later asynchronous patching or third-party AMD component behavior. Strings mentioning factories, device/queue vtables and command lists corroborate the graphics focus but do not close every target/lifetime contract. There is no complete foreign patch-range inventory against either game profile and therefore no claim of proven non-overlap across all execution paths.

The addon also registers a vectored exception handler at RVA 0x30572 with handler RVA 0x118C0. Its purpose and control flow were not audited. The AMD FidelityFX DLL internals likewise remain outside this bounded comparison.

## Conditions and remaining conflicts

- Do not overwrite another proxy with the same filename. The external README explicitly declares its dxgi.dll incompatible with a simultaneous ReShade dxgi.dll installation.
- The README suggests winmm.dll or version.dll for optional OptiScaler. An OptiScaler installed as version.dll would collide with the documented Base bootstrap filename. A different loader arrangement needs its own verified forwarding/loading contract; arbitrary DLL renaming is not a demonstrated solution.
- NativeModBase's process claim prevents duplicate copies of its own host. It does not coordinate this foreign graphics addon. The SDK's subscription/composition guarantees cover cooperating consumers, not independently loaded native DLLs.
- Host byte guards can reject changed checked dependencies when they are inspected. They are not a process-wide patch registry or continuous monitor and do not guarantee detection of later foreign changes. Keep guards intact; do not bypass a rejection to force coexistence.
- Frame interpolation must not be assumed to advance simulation. Correct separation of render callbacks, native command/state work and game updates still needs runtime evidence for the combined setup.

## Acceptance still needed

For each exact supported game build, record the executable identity, graphics driver/API and every installed proxy/addon. Compare Base alone, the external package alone and both together, initially without additional overlays/OptiScaler. Verify actual loaded modules, Base profile/capability/activation logs and anno_fg/anno_fg_host logs. Exercise frame generation off/on across required restarts, load/reload, combat/notifications/blueprints, menu changes, resize/fullscreen transitions and shutdown. Treat a successful startup as loader evidence only; visual correctness, native effects, stability and save/MP behavior remain separate outcomes. No installation or live execution was performed for this review.
