// C++17 with sdk/ as the include root. No runtime host or game is needed for main().
#include <NativeModBase/typed_hook.h>
#include <Anno1800Types/catalog.h>

// Only for an audited argument 0 that points to the GameObject base and is
// readable for this callback. The returned GUID is a copy, never a borrowed view.
std::optional<std::uint32_t> read_guid(const NmbFrame& frame, const NmbHostInfo& host) {
    using Object = anno1800::catalog::GameObject;
    const auto view = Object::layout.inspect(nmb::object<void>(frame), host.executable_sha256);
    if (!view) return std::nullopt;
    return view->read(Object::guid);
}

// Synthetic fixture. A real module receives the frame and uses api->host_info().
int main() {
    using namespace anno1800;
    std::array<unsigned char, catalog::GameObject::layout.extent> bytes{};
    bytes[catalog::GameObject::guid.offset] = 73;
    NmbFrame frame{};
    frame.size = sizeof frame;
    frame.layout = nmb::signature<void(void*)>();
    frame.args[0] = reinterpret_cast<std::uintptr_t>(bytes.data());
    NmbHostInfo host{};
    host.size = sizeof host;
    host.abi_version = NMB_ABI_VERSION;
    for (const char* hash : {profiles::ubisoft34203, profiles::steam34201}) {
        host.executable_sha256 = hash;
        frame.pointers = {};
        frame.pointers.observe = 1;
        if (read_guid(frame, host)) return 1;
        frame.pointers = {};
        frame.pointers.read = 1;
        if (read_guid(frame, host) != 73u) return 2;
    }
    host.executable_sha256 = "unverified";
    if (read_guid(frame, host)) return 3;
    return 0;
}
