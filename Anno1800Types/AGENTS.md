# Anno1800Types development

Follow the [native repository instructions](../AGENTS.md). Keep this optional C++17 library header-only and independent of the host and consumers. Never add interception or address discovery here.

Every actual game layout needs an exact executable hash and feature audit covering object identity, field offsets, widths, access, lifetime and synchronization. Link the evidence and scope. Keep unverified examples synthetic. Test profile isolation and bounds in tests/views.cpp. Do not retain borrowed addresses.

Expose the common catalog name only for Both records. Preserve exact hash checks, profile-specific access and tag isolation. Test accepted and rejected hashes for both read and write paths.

The maintained records are in layouts/*.def and, for shared host fields, NativeModBase/layouts/*.def. Move a record when ownership changes. Never edit generated catalog.h or profiles.h by hand. Regenerate with tools/catalog.py --write, run its read-only check, then build/test the standalone library and repository package. Keep documentation-only uncertainties outside the usable field set. Preserve historical audit receipts.
