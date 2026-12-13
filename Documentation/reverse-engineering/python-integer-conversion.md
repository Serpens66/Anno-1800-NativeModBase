# Python integer conversion and native argument widths

This closes a selected frontier in [binding extension](script-binding-extension.md#narrow-next-audits-that-make-implementation-reviewable), using current Ubisoft executable SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` and the installed `python35.dll` SHA-256 `77f7c39786ac5112d553afb3f31551cfc1a1c26e4b0425fff1c8c951e96ea82a`. EXE and DLL RVAs are explicitly separated. [Evidence](baseline/evidence/python-integer-conversion-20261213.json) records native bytes, original import-name cells, selected DLL ranges and two accepted Rizin/Ghidra exports. No interpreter, game operation or event was executed.

## The selected int32 adapter

EXE `0x13317F0` calls converter `0x13A5C70`. Its inputs are RCX = output wrapper, RDX = invocation context. Context `+0` supplies the callable descriptor, `+8` supplies the argument reference and `+0x20` points at a policy byte. The invoker reads that byte and masks its **least significant bit** into R8B at `0x1331816..0x133181A`; it does not pass a constant zero. The earlier chapter's phrase “policy bit 0” denotes a bit position and must not be interpreted as a universally false policy. Other descriptor flags and the policy's producer/overload-pass lifecycle remain outside this audit.

The converter receives RCX = output int32 pointer, RDX = PyObject pointer, R8B = fallback enable byte. AL reports conversion success. Output storage is written only on success at `0x13A5D71`. A conversion failure in this invoker skips the native target and writes internal wrapper sentinel `1`; its outer error/overload consumer is still required to establish the Python-visible exception. On success, the native target receives the converted DWORD in ECX, returns signed int32 in EAX, and the adapter sign-extends it before `PyLong_FromSsize_t`.

## All branches of the converter

| Input/result | Native route | Consequence |
| --- | --- | --- |
| Null PyObject | `0x13A5C8E` to false return | No output write. |
| Exact Python float type or a float subtype | Type comparison, then `PyType_IsSubtype` | Rejected before numeric conversion, even if fallback is enabled. No blanket float truncation. |
| `PyLong_AsLong` returns a value other than -1 | Immediate successful store | Signed int32 output. |
| `PyLong_AsLong` returns -1, with no error | `PyErr_Occurred` is null | Valid integer -1 is stored; it is not confused with failure. |
| -1 with an error other than TypeError | `PyErr_ExceptionMatches(TypeError)` false | Clears the Python error and returns false. OverflowError therefore does not escape this converter directly. |
| -1 with TypeError, fallback disabled | Clear error; test R8B-derived saved byte | Returns false without fallback. |
| -1 with TypeError, fallback enabled, `PyNumber_Check` false | Numeric gate | Returns false; arbitrary int-parsable strings are not admitted by this fallback alone. |
| -1 with TypeError, fallback enabled, numeric gate true | `PyNumber_Long`, nullable result wrapper, `PyErr_Clear`, recursive call with R8D=0 | At most one fallback retry. Normal cleanup decrefs the temporary result and invokes its type deallocator if needed. |

The fallback wrapper `0x1383A0` simply stores the returned Python pointer, including null; it does not raise on null in its inspected body. A null `PyNumber_Long` result is followed by error clearing and a recursive null rejection. This closes a failure branch that would be missed by assuming a generic Boost.Python wrapper always throws for null.

The converter clears errors from rejected conversions, so a caller cannot infer the final exception class merely from the underlying CPython API. Its false/sentinel result may be consumed as an overload mismatch. No direct Python test of the final error message/class was performed.

## Signed range verified in the installed CPython DLL

These are **DLL RVAs**, not EXE RVAs. Export `PyLong_AsLong` at `0x1002C0` calls `PyLong_AsLongAndOverflow` at `0x100180`. The latter accumulates Python long digits with 32-bit arithmetic, accepts positive magnitudes up to `0x7FFFFFFF` and the negative special case `0x80000000`, and sets its overflow output otherwise. The wrapper maps overflow to `PyExc_OverflowError` with the actual diagnostic `Python int too large to convert to C long`.

For successful conversions the resulting domain is therefore **-2,147,483,648 through 2,147,483,647**, including -1. Python's arbitrary precision does not enlarge this native parameter. These are numeric representation bounds, not a valid Asset GUID, participant ID, product ID or array-index domain. Each game operation still needs its own semantic parameter audit.

Non-integer objects can reach `_PyLong_FromNbInt` (DLL `0xFFC10`) through the inspected `PyLong_AsLongAndOverflow`. It calls the object's numeric conversion slot and verifies the returned integer type; the native diagnostic explicitly identifies `__int__ returned non-int`. Thus this converter is not an exact-Python-int-only type check. Custom conversion code can execute during argument validation, even before the native game target is invoked. Do not design a host around the assumption that Python argument conversion is side-effect-free or cannot re-enter script code. The exact handling of all user classes, booleans, inherited slots and warning filters is not separately runtime-certified here.

`PyNumber_Check` at DLL `0xC2350` is a small leaf: nonnull object, nonnull numeric method table, and a nonnull slot at `+0x80` or `+0x90` yields true. The direct successful conversion already accepts the numeric integer slot; the later `PyNumber_Long` fallback can consult additional conversion paths. This audit records that selected gate and retry, not a universal coercion matrix for every Python type. `PyNumber_Long` has multiple unwind fragments; its complete byte range `0xC3F60..0xC435B` was inspected, including null, integer, numeric-slot, secondary method and string/buffer/error alternatives. The EXE's preceding float and numeric gates still apply.

## Implications for stronger scripting interfaces

An extension should state both the **native width** and the **conversion policy**. A Python int signature alone does not establish exact type acceptance, lossless unsigned32 support or a final exception. Operations with UINT32 identifiers, full64 OIDs, strings or floating-point arguments need their own adapters; do not reuse this signed-int32 adapter by casting after conversion. Custom conversion can run Python code, so receiver validation and thread/reentrancy rules must remain valid across conversion and native dispatch.

The existing adapter proves a reusable sequence: conversion -> success gate -> native target -> result conversion, with explicit internal failure representation. A future host may choose exact-type validation and clearer errors, but that is new host policy, not the current game's established behavior. Retain the [independent host's typed value boundary](native-host-independence.md); no consumer receives game pointers or a right to invoke these addresses directly.

Remaining closure: policy producer and overload passes; outer sentinel/error consumer and final exception; complete conversion matrices for other signature families; overflow/width behavior of unsigned and64-bit methods; live acceptance, callback reentrancy, lifetime and MP. No game installation, native hook or save modification was performed.

## Independent Binary Ninja cross-check

[The Binary Ninja continuation](binary-ninja-followup.md) independently reads this EXE converter/invoker and the installed DLL conversion routines through the configured native MCP service. Selected Pseudo C, MLIL SSA and disassembly outputs are complete and selected view bytes match the source modules. Its inferred return types and unresolved original import calls are explicitly qualified; the instruction audit above remains the width/name authority. This is another static view, not a live conversion or game test.
