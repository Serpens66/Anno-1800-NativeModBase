#pragma once
#include "participant_profile_read.h"
#include "item_allocation_hook_check.h"

namespace nmb::participant {
// Pin both halves of each range. The trade panel and newspaper
// have adjacent ranges owned by the regional filters.
struct ListenerSite {
    const char* name;
    unsigned entry[2],before,after;
    void (*adapter)();
    void **original,**resume;
    const char *prefix[2],*suffix[2];
    item_allocation::HookCheck::Entry instruction=item_allocation::HookCheck::Entry::Nine;
    unsigned continuation=9;
};
inline constexpr ListenerSite listenerSites[]{
    {"Participant.VirtualListener0",{0x9d88d0,0x9dc220},0x2f,0x3e,VirtualListener0,
     &VirtualOriginal[0],&VirtualNext[0],
     {"a5ee5a29e16e0bb8c0d2a86a2e8a8bfe8b6d54e9e81993840dad381cb24e6c8c","c9cf4e0f5d31eee53b8ba907408dbee27e6e42f92400976c14ac5bdd746eefb9"},
     {"d3f5318c37e7dd3fe66d0667222864113de3ca95255afa802987214ac709b261","d3f5318c37e7dd3fe66d0667222864113de3ca95255afa802987214ac709b261"}},
    {"Participant.VirtualListener1",{0x9d9460,0x9dcdb0},0x2f,0x3e,VirtualListener1,
     &VirtualOriginal[1],&VirtualNext[1],
     {"71e92d029fe17d313ba197150bd574ff5e0ca4ce09e4c966a6878af5149f64e0","89302c0dfa0f1d224956f3a8d72d2be05ab238c3e54f1a9bf3c48f5f22b92477"},
     {"ffc218db7753e58ec4de68dc1f3af0da9e5e613f19a67edf0f3054a796a07396","ffc218db7753e58ec4de68dc1f3af0da9e5e613f19a67edf0f3054a796a07396"}},
    {"Participant.VirtualListener2",{0xf6cb40,0xf704e0},0x2f,0x3e,VirtualListener2,
     &VirtualOriginal[2],&VirtualNext[2],
     {"67e948eb30768b09c3e0fb68bca12d27bf9f30c3bc375fbb808c893442cebe2b","2dca3e64af84e574b7cee2b41c2c1d78eb6194b3b85e1d2d39778dca81b221f1"},
     {"824d2dee7e1875dd726c676d2fa931d2b64cfa115dc87bc4d9e421007367ed51","824d2dee7e1875dd726c676d2fa931d2b64cfa115dc87bc4d9e421007367ed51"}},
    {"Participant.VirtualListener3",{0x69441f0,0xf3e2600},0x2f,0x3e,VirtualListener3,
     &VirtualOriginal[3],&VirtualNext[3],
     {"6fb22511afbeeadbeff4db272759b5167c8b44940f8520dc2f96edd7643cf5d0","d7886f06364b29045d5d8e93767368c78921192e5ef377e8a237c39323e0b185"},
     {"c2c6f4f2a8a0ebfd71bf1b60ff9a95032dfe1e563456ca499d8433138a054091","fafe39c6c8e0cb06b56e2b3fe81c96577f4f8d80403b8e3e2391aac288578a8a"}},
    {"Participant.VirtualListener4",{0x69c91d0,0xf47b480},0x2f,0x3e,VirtualListener4,
     &VirtualOriginal[4],&VirtualNext[4],
     {"e3c6d53cae9395fa83528a4b54770b2a711ca0fd3b0203ba5fe007e672c9ae64","ef2fea8d20a23b88c68d17fd647e4dc271df35dfe10d60fa83fcb1f89021377d"},
     {"2036fb3fe735b31be894ad4f3352e4a81989d615c2145e60e75b254b49a6d3ef","9ea99a2b00a690e0b4621c511664752d920d2b80ec3219d7933890affd36ec5f"}},
    {"Participant.VirtualLoop",{0xe4fd30,0xe536d0},0x30,0x3d,VirtualLoop,
     &VirtualOriginal[5],&VirtualNext[5],
     {"8deff1f85043540ea4e224568dae14d1b17bea35f838a133af810ce265c88b16","029beaed1e2a6dc1ed99d8280ee298a16a315851af5b15cbaeddd9c74b84abda"},
     {"f445cca33f87af0f2fc896077181818e59155ed4639180099b0041f064a791f3","f445cca33f87af0f2fc896077181818e59155ed4639180099b0041f064a791f3"}},
    {"Participant.SecondPartyAppend",{0x73c5c0,0x73fe80},0x2b,0x3e,SecondPartyAppend,
     &SecondPartyOriginal,&SecondPartyNext,
     {"192ddd4b0e58f115dca4cc9c84fa1dfdbd170bf0a4aaa3fe62f8d27ffb61bbb3","192ddd4b0e58f115dca4cc9c84fa1dfdbd170bf0a4aaa3fe62f8d27ffb61bbb3"},
     {"ad13527028badaac9a02fc82ee5512a94cd47f320d19c0e539acc8392b0c6801","1416a2ca79d323140ec618c67842d21c1bed9ee974aaefea516e1759e07796c0"}},
    {"Participant.ScopeDisplay",{0x258e916,0x2592286},0x2e,0x1b1,ScopeDisplayProfile,
     &ScopeDisplayOriginal,&ScopeDisplayNext,
     {"f52e5ded6a8fc3fada36ad3093b85d42216498ec488d1aa7b91abbc299289bb2","2f4a170b7c642b1090cfb89ce64c1e1f16314e014072b0447a3dcadbff5eedc4"},
     {"4c304a7a9205972e9bf099a956e5af7c2dd290561d5827b87f70be816735016a","160d8e44fd98555f43c1a236410ff080fdb0298545a0ebf261497afefca5e1f8"}},
    {"Participant.ScopeNews",{0xb89440,0xb8cde0},0x63,0x10e,PartyScopeNews,
     &PartyScopeOriginal[1],&PartyScopeNext[1],
     {"784444cb5b54a243e75f0cb6668522231dd552c1d5a87d40e36442b70eef6060","3b6c2c51527951473e295b1660cf5fcfed992b6d04c70750507ba807648cc9f1"},
     {"76cb60ebfb1ceb224f84a7bd1ce2a4924bf8598137f554cb80c5552194ec6e94","297441542af7b439f35fa26821df7ab212eb2d3acfcd6c0cd357372b7eee2f95"},
     item_allocation::HookCheck::Entry::Eight,14}
};
}
