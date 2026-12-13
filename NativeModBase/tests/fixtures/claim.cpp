#include "host_claim.h"
namespace { nmb::HostClaim claim; }
extern "C" __declspec(dllexport) int __cdecl TryClaim() { return claim.try_claim()?1:0; }
