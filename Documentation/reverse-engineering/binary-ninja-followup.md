# Binary Ninja: usable analysis and bounded donor knowledge

This continuation uses the relocated native repository and the newly configured local MCP service. The [session receipt](../reference/binary-ninja-session-20261213.json) records actual tool/export hashes, two module identities and bounded original-byte comparisons. This is static analysis, not a game, Python-interpreter, save or multiplayer test.

## The verified tool path

Binary Ninja Free 6.0.10905 is usable through its native MCP service. In this audit it returned complete selected Pseudo C, disassembly and MLIL SSA output for the installed Anno executable and Python DLL. The 75-tool catalogue is distinct from the donor's Python-plugin/bridge toolkit. An imported README claiming Personal edition and an automatically loaded plugin describes the donor's setup, not this installation.

The local service is configured centrally; local users resolve the current catalogue and Binary Ninja MCP guide from their shared tool installation. This repository does not require that personal directory for external readers. Other users must supply an equivalent working MCP connection and their own matching game files. No plugin install, settings change, cloud upload or new Python runtime was needed for this audit.

The established call sequence is `bn_open_item_open` with a filesystem `path`, `kind:"file"` and `setActive:true`; read its returned view handle; select that handle per session with `bn_binary_view_set_active`; query `bn_function_decompile`, `bn_function_il` or `bn_function_disassembly` using an exact function-start VA. MLIL SSA uses `level:"mlil", ssa:true`. Do not reuse session view handles as stable file identities. The local gateway coordinates session selection, but files and analysis state remain shared; coordinate annotation/save/close operations when another chat uses the same item.

For reproducible evidence, record the executable hash and image base independently, retain the complete response, check `isError`, pagination/counts, `truncated` and `needsUpdate`, then compare selected `bn_memory_read` bytes against the original PE. Background whole-file analysis was still active during these selected queries; complete output for a function is not whole-module analysis completion. The exports, rather than a saved analysis database, are the durable output of this pass. No raw-file save command was called. Safe database creation/save-as was not established by this audit.

## Current script conversion cross-check

| Module and identity | Selected functions | What the independent views establish |
| --- | --- | --- |
| Anno1800.exe, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred base `0x140000000` | RVA `0x13A5C70`, `0x13317F0` | Null/type rejection, valid minus-one handling, error-clearing branches, bounded recursive retry and the caller's least-significant policy bit. |
| python35.dll, SHA-256 `77f7c39786ac5112d553afb3f31551cfc1a1c26e4b0425fff1c8c951e96ea82a`, preferred base `0x1E000000` | RVA `0x1002C0`, `0x100180`, `0xFFC10` | C-long conversion, signed32 overflow boundaries and the user-code-capable numeric conversion slot. |

The [integer conversion chapter](python-integer-conversion.md) owns the parameter/branch/lifetime contract. This closes a useful gap for extending Python: a Python `int` signature does not imply unsigned32/full64 support, float coercion, side-effect-free validation or a specific final Python exception. Revalidate game receivers across any user-code-capable conversion; engine authority and the GIL remain different contracts.

Two decompiler limitations were visible in the actual output. First, the DLL Pseudo C inferred a 64-bit return representation for a Windows C-long path, while DWORD operations, the signed32 extrema and the independent byte audit establish the native width. Second, Anno's original import cells are represented in this file by hint/name references. Binary Ninja rendered warning-marked calls to small `0x5E4...` values and omitted some inferred arguments. Those are incomplete static import/type models, not proof that the game calls invalid addresses. Join the [original import-cell audit](script-binding-extension.md#python-registration-a-typed-callable-and-conversion-pipeline) before assigning CPython names or trusting the generated call prototype. Prettier output cannot override the instructions.

## What the retained donor database adds

The supplied database is a useful discovery corpus, with independently recovered snapshot26 metadata: **45,632 persisted PE symbol records** (45,618 function-kind records and14 data-kind records) and **eight user type records**. The latest snapshot embeds430,808,600 source bytes. Streaming those stored file sections and hashing their reconstructed contents yields exactly the retained Steam-reference EXE hash `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`. This establishes a stronger source join than a filename. It does not authenticate that modified Steam distribution or close its gameplay semantics; read the [build comparison](build-comparison.md).

The database SHA-256 is `3a5f0e52bb848eb791a1f24856e30f464d0948893b7877a2ee0fbd890d030198`. Selected SQLite fields were read with read-only/immutable flags; bounded LZF reconstruction was checked against declared lengths and strict JSON parsing. The database was not opened by Binary Ninja in this audit. Its size/mtime were unchanged, and no new analysis was saved over it. Raw names/types remain local ignored research, not a copied public database or a second maintained baseline.

The eight declared user types are AnnoTrackElementAnimation, AnnoAnimationConfig, AnnoPropDescriptor, AnnoSequenceConfig, AnnoFeedbackActor, AnnoGraphicNode, AnnoMaterialTemplate and AnnoTrackElementAttached. They offer leads for graphics/animation/feedback work. Their declared packing, widths and field names are donor annotations: none is promoted as a verified current Ubisoft memory layout. Automatic type confidence255 in that file is a tool annotation, not independent engine proof.

Names also supply leads for scripting, upgrade, quest and production audits. A concrete caution is donor name `lua_onObjectBuilt` at RVA `0x15EC1D0`: its bytes are a selector27 load and a tail jump to `0x15FC660`. The audited current Ubisoft Python getter at `0x15E8810` also selects27, but at another address and dispatcher. The donor's `lua_` prefix alone therefore proves neither Lua exposure nor equivalent payload/lifetime. It is not a migrated hook target. Full registration, converter and caller audits are still required.

## Use in future research

Use the existing curated catalogue first, then donor names/types to select a bounded question. Analyze the exact target build with MCP and an independent instruction view. Preserve each module's RVA namespace; validate producer, parameter width, owner/context, error and terminal consumers before changing a hook or scripting API. New semantic findings belong in the owning native chapter and catalogue; donor candidates remain separately qualified. No NativeFixes consumer receives raw pointers or private detours because an analysis tool found an address.
