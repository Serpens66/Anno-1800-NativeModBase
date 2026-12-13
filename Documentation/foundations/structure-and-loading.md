# Loading milestones and native ownership

<a id="comparing-intermittent-startup-failures"></a>
A data-mod load pass, UI readiness and a native host activation are separate milestones. Do not infer completion of any one from a visible menu marker. NativeModBase performs exact-profile/loaded-byte preflight, registers consumers and owns physical hook activation. A successfully loaded DLL or a prepared capability is not necessarily active.

For intermittent startup problems capture the actual manager transitions, callback completion, load pass and UI observations. The [startup audit](../reverse-engineering/modloader-startup.md) preserves bounded state/error branches and historical test conditions. Its source/build evidence does not establish a general launch diagnosis or all storefront behavior.

Ordinary package metadata and dependency ordering are external to this host's C ABI. They cannot authorize a private consumer detour or substitute for native capability ownership.
