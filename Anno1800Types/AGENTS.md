# Anno1800Types development

Follow the [native repository instructions](../AGENTS.md). Keep this optional C++17 library header-only and independent of the host and consumers. Never add interception or address discovery here.

Every actual game layout needs an exact executable hash and feature audit covering object identity, field offsets, widths, access, lifetime and synchronization. Link the evidence and scope. Keep unverified examples synthetic. Test profile isolation and bounds in tests/views.cpp. Do not retain borrowed addresses.
