# Shared hooks and migration to SDK 4

Players install the Win64 ASI loader separately. Keep a working loader and never replace someone else's version.dll. Independent ASIs remain independent. Only cooperating modules in NativeModBase/modules/ participate in these rules.

## Migrating a DLL

Rebuild x64 modules against module_api.h, export NativeModDescribe and advertise ABI 4. Use one stable module ID. Accepted DLLs remain resident. Never start threads, modify gameplay or attempt physical interception in initialization. A failed initialization invalidates all provisional registrations from that DLL.

The old observers directory and AnnoHookModInit entry point have been retired. Include api.h for the read-only capability IDs. For example, register this callback from a module initializer.

    #include "module_api.h"
    #include "api.h"
    static uint32_t __cdecl OnWarning(const NmbEvent* event, void*) {
        if (event->payload_size == sizeof(uint32_t)) {
            const auto guid = *static_cast<const uint32_t*>(event->payload);
            // Inspect the GUID on this thread. Do not retain the payload.
            (void)guid;
        }
        return NMB_VOTE_NONE;
    }

    static int __cdecl Init(const NmbApi* api) {
        if (!api || api->version != NMB_ABI_VERSION || api->size < sizeof(NmbApi)) return 0;
        if (!api->begin_group("warnings")) return 0;
        const int ok = api->subscribe(NMB_CAP_ATTACK_NOTIFICATION, OnWarning, nullptr);
        return api->submit_group(ok);
    }

    static const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION,
        NMB_ABI_VERSION, 0, "example.warning", "1", Init};
    extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() {
        return &module;
    }

NMB_CAP_LOADER_PASS delivers a zero GUID. Both events carry their sequence in NmbEvent. A changed snapshot or invalid vote is discarded. Existing gameplay policies keep their typed rules, including irreversible DENY votes.

## Feature boundaries

Start a separate group for each independent feature. Submit every opened group, including failed ones. A failed submit can be followed by another group. Return success from init when at least one group was submitted successfully. A module using subscribe alone gets one implicit group. Use either implicit or explicit groups. Session storage keeps its module namespace, with access limited to callbacks of the group requesting it. Built-in operations stay fixed for the session.

Registration is provisional. After initialization use group_status with the token returned by begin_group. Retain only your own tokens. set_enabled changes participation for approved detour-only groups on future calls. It never removes code. A rejected group cannot be enabled. An uncertain backend installation disables delivery for the batch, retains reachable code and requires a restart.

## Adding a new function entry

Supply an audited descriptor with add_detour inside an explicit group. A profile identifies the exact main executable by SHA-256. Use the audited relative entry address and 20 to 64 expected original bytes from that build. Do not derive expected bytes by copying live memory. The test image in tests/shared is a controlled fixture only. Verify function boundaries, callers, thread, parameters, return semantics, side effects and safe omission of the original independently for every build. The host cannot infer those facts from a matching byte sequence.

### Declaring a signature in SDK 4

Use the C++17 header typed_hook.h or fill NmbSignature directly from C. The example assumes an open group and previously verified profile data. The function type is an example, with no associated game address.

    #include "typed_hook.h"
    using Target = double(int32_t, float, double, void*, uint64_t, double, float);
    static int Register(const NmbApi* api, uint32_t rva, const char* hash,
                        const uint8_t (&expected)[24]) {
        NmbDetour d{};
        d.size = sizeof(d);
        d.rva = rva;
        d.sha256 = hash;
        d.bytes = expected;
        d.length = sizeof(expected);
        d.id = "example.scale";
        d.signature = NMB_GENERIC;
        d.layout = nmb::signature<Target>();
        d.permissions = NMB_EDIT_ARGS;
        d.before = [](NmbFrame* frame, void*) {
            if (!frame->skipped && nmb::argument<float>(*frame, 1) > 10.0f)
                nmb::set_argument(*frame, 1, 10.0f);
        };
        return api->add_detour(&d);
    }

The host builds one libffi Win64 closure per generic entry and owns the original call. A new combination of supported types needs no host change. The module needs no libffi dependency. Use before and after with NmbFrame. The SDK also supplies result<T>, set_result and skip (with a replacement for a non-void result). A mismatched getter returns zero and a mismatched setter returns false. Use exact types. Access the low bytes of each slot for a C implementation, with unused bits zero.

- Standard Windows x64, 0 to 32 fixed arguments, signed and unsigned 8/16/32/64-bit integers, bool, enums by underlying type, float, double and pointers. Void is a result only.
- Pointers default to nullness. Explicitly describe a verified implicit object argument as a pointer. See the per-slot access contract below.
- Unsupported contracts include variadic calls, vectorcall, aggregates passed or returned by value, hidden result buffers, C++ exceptions crossing the adapter and arbitrary instruction sites. A wrong declaration can crash the process even if every participant agrees.
- **Declare every stack argument slot the target touches, even if its callers pass fewer values.** Optimized code uses the slot of an unused argument as scratch space. With a detour in place, that slot belongs to the host's closure frame, and the write destroys saved registers. The crash then happens inside the host after the callback. Vanilla's rail path search `B35390` does this with the fifth slot. Offline tests with a substitute target do not find it. Search the target body for writes above its own frame, at entry RSP+28h and higher.
- The compact NMB_I32_I32_I32 and NMB_VOID_I32 forms still use pre/post with NmbCall. Each has 32 precompiled fast entries. Additional entries and mixed compact/generic registrations use the dynamic path. There is no fixed total site count. Each entry allows 64 listeners and dispatch nests up to 16 levels.

The decoder requires at least 40 readable executable bytes. Patching above the supplied entry is disallowed. IDs contain 1 to 64 lowercase ASCII letters, digits, dots, hyphens or underscores. Use a unique registration ID within each module.

At one entry the normalized types must agree. Each listener's own expected bytes must match. Different lengths and permissions are allowed. The conflict range covers the first 20 bytes independently of fingerprint length. Incompatible or overlapping candidate groups are rejected together. Known host sites remain reserved even if their provider fails. A local unsupported entry rejects its dependent groups before activation. Capacity is assigned by module ID then group ID, with each group admitted as a unit. An incompatible external change is left untouched. No automatic chaining of foreign patches is attempted.

Each participant receives a private NmbFrame or compact NmbCall for the duration of a callback. Set state in Pre to pass a private 64-bit value to the same participant in Post. The user pointer remains module-owned. Pre and Post each run in ascending signed order, then by module ID and registration ID. For example, declare these callbacks only on a compatible two-integer target with the appropriate permissions.

    static void __cdecl Pre(NmbCall* call, void*) {
        if (!call->skipped && call->args[0] == 99) NmbSkipWithResult(call, 100);
    }
    static void __cdecl Post(NmbCall* call, void*) {
        if (call->result > 105) call->result = 105;
    }

- NMB_EDIT_ARGS permits editing declared arguments in Pre.
- NMB_SKIP permits NmbSkipWithResult in Pre or NmbSkip for void. A veto survives subsequent callbacks. All participants still get their turns.
- NMB_EDIT_RESULT permits editing an existing result in Pre after a veto and in Post. It is invalid for void. Replacing a result cannot undo gameplay effects.
- A zero permission mask is observational. Changing metadata or making an invalid edit discards that callback's changes. Never let an exception cross the ABI. A native crash or arbitrary memory corruption cannot be isolated by this contract.

A callback re-entering the same site bypasses that site's participants. Other sites and ordinary recursion from the original are independent within the depth bound. The original executes once per invocation unless vetoed. The original function and trampoline remain private. Live unloading is unsupported.

## Optional object access

Each generic registration has its own NmbPointerAccess in d.pointers. Each mask uses bit i for argument i (0 through 31) and NMB_RESULT_BIT for the result. Unused, scalar or compact slots reject the registration. Each callback gets a fresh projection of the current values. With no opt-in a pointer slot contains only 0 or 1. Any opt-in exposes the actual address. Request the minimum needed.

| Mask | SDK operation | Effect |
| --- | --- | --- |
| observe | nmb::identity(frame, slot) | Compare a borrowed address within the invocation |
| read | nmb::object<T>(frame, slot) | Const access |
| write | nmb::mutable_object<T>(frame, slot) | Mutable and const access to the actual object |
| replace | nmb::replace_pointer(frame, slot, ptr) | Change an argument in Pre or an existing result in Pre/Post |

Slot defaults to 0 for identity and object helpers. Use NMB_RESULT_SLOT for a result. The SDK returns null or zero for missing access, an absent result or a null value. A pointer replacement takes effect in the ordered chain and is forwarded to the original for arguments or to the caller for results. Replacing a pointer does not transfer ownership automatically. Use NMB_SKIP plus replace on the result for nmb::skip_pointer(frame, ptr). NMB_EDIT_ARGS and NMB_EDIT_RESULT grant scalar edits only. NMB_EDIT_RESULT is invalid on pointer results. Metadata, permission and phase checks are repeated by the host. A callback can still be discarded after a helper succeeds.

### Read a shared game object

Use the common catalog type for both profiles. The following helper assumes the host ABI and host information were validated during initialization. Call it only inside a callback whose slot 0 is an audited, live GameObject base. Declare `d.pointers.read = UINT64_C(1)` on the generic descriptor before registration. A different receiver or adjusted subobject requires its own layout.

    #include <NativeModBase/typed_hook.h>
    #include <Anno1800Types/catalog.h>

    std::optional<std::uint32_t> read_guid(const NmbFrame& frame, const NmbHostInfo& host) {
        using Object = anno1800::catalog::GameObject;
        const auto view = Object::layout.inspect(nmb::object<void>(frame), host.executable_sha256);
        if (!view) return std::nullopt;
        return view->read(Object::guid);
    }

The host supplies the exact hash through `api->host_info()`. Never substitute a constant or infer a build from a storefront. The compiled example in `sdk/examples/read_game_object.cpp` uses synthetic bytes and checks both profiles, unknown hashes and denied reads. For a host-only SDK, add the optional Anno1800Types package and use the same include root.

Only an audited writable slot with explicit permission may use `Object::layout.edit(nmb::mutable_object<void>(frame), host.executable_sha256)`. A layout does not grant permission. Keep the view local to the callback. Code RVAs, signature evidence and expected bytes still belong to the exact executable. A typed capability already supplies a value snapshot and requires no object access.

**Direct writes are immediate.** They can affect subsequent callbacks even if the frame is rejected, an exception is caught or the original is skipped. Read and write intent is cooperative. Native code can cast an address. Never retain a borrowed pointer or put it in callback state. Audit nullability, ownership, synchronization, aliases, and the lifetime of replacement objects through the last possible use. The original or another callback may destroy the object before Post. Never dereference it there without independent evidence. The SDK cannot prove the validity of an address or protect against an invalid dereference.

Status exposes the declared masks. overlapping_writers marks slots with multiple admitted write or replacement declarations at one site, including disabled peers. It is an advisory signal, not field-level conflict detection. Aliasing through different arguments or sites is invisible. The host logs masks without printing addresses.

## Diagnostics

Read hook_count and hook_at after planning. Initialize NmbHookStatus.size before each query. The host owns the returned strings. A row identifies the owner, group, registration, order, state and reason. A nonzero RVA identifies a shared function entry. For a built-in subscription use the capability ID. A group rejected before it registered a target may have an empty ID. Installed denotes a successfully published site or binding, even when a particular listener is inactive. callback_faults counts invalid edits and caught failures for each shared detour registration. Use host.log for activation details and policy errors. NativeModBaseCheckHooksV1 reports detected changes to published host writes without repairing them.
