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
    unsigned steamExtra=0;
    unsigned offset(bool steam) const noexcept {return before+(steam?steamExtra:0);}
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
     item_allocation::HookCheck::Entry::Eight,14},
    {"Participant.RosterProfile",{0x9b75d0,0x9baf20},0xd9,0x173,RosterProfile,
     &RosterOriginal,&RosterBranch,
     {"f870e5303f15a04ae383d59d3a18d3320f717e232540f6d966299d3c39696192","a922453c06d19051f6716348c7f07682b46d1d0040df42e19267efc3038ae5e8"},
     {"1ec9609978ba3aad944cf30b74b6827eb741f2d206db0e9f8ad3e59294086312","3bad23fffad2963dcdcf1f4ee802b5f491cc9294970d5d63d7061d869dcdfd53"},
     item_allocation::HookCheck::Entry::Nine,9},
    {"Participant.SelectionProfile",{0x27f3ec0,0x27f77a0},0x1c5,0x1df,SelectionProfile,
     &SelectionOriginal,&SelectionPirate,
     {"da8380660649a51e38085670e212ec6ab39c3d1eadf6045105a4f1bb80d07190","a63659030068732cbd88867c87202b2e49b4f2c3c29f0daaa66e744cce666843"},
     {"e40d4b06aac23be43a364cbf425087a428827249e28461bcc79194928d08f9d3","afa9f9548caf77e81afeb3ca8e580e21a6721b225685019fcc5cf90dc3c7bbdb"},
     item_allocation::HookCheck::Entry::Nine,11},
    {"Participant.SelectionRowFirst",{0x27f0f90,0x27f4870},0x71,0x417,SelectionRowFirst,
     &SelectionRowOriginal[0],&SelectionRowBranch[0][1],
     {"d71aaa042579babc85c90f0264784f5537cdeaa184c8efd0e7433aaaf5c571cf","57eb0fa773c1b656c5359d2e0e2903826b90d4b2083a201edbef757d2c19b1e7"},
     {"d10abd8611e55bb8833a58febbb6b9620cf8340f92ed02cc6d89660e61d568bf","7217b52dbdbe8db4b94f58d63e7c2f24a7d3c3b9565b14cf0e29051756c5f3c6"},
     item_allocation::HookCheck::Entry::Eight,14},
    {"Participant.SelectionRowSecond",{0x27f1420,0x27f4d00},0x71,0x617,SelectionRowSecond,
     &SelectionRowOriginal[1],&SelectionRowBranch[1][1],
     {"9114fe363b91a9ee319edd1013869a647191e45f7f3f0f0db4453482380d151d","219483188429ef7f27103b18b7b843704e647c74dbecc11ea2c5f2abb176a79c"},
     {"df60ef6e22571786f1b260147ab0b6da058c6dbb6ccef1d171cee4ac2488af13","3e4017f89aad126c5d0c3f3380302bb2b6b30543015f4be6163556b9e0831585"},
     item_allocation::HookCheck::Entry::Eight,14},
    {"Participant.SelectionGridProfile",{0x27ee840,0x27f2120},0xfe,0x1d3,SelectionGridProfile,
     &SelectionGridOriginal,&SelectionGridLookup,
     {"445dbd8f4805d877b166bedac8352223109d8fdd96b9b9c197bcef4933aaa302","24740cfefa585ac59d1fb26ed2b77583698444e0d388b1166cea152a4a978810"},
     {"de900d39acf9a50bdf74f57128ece887ca561dd86c5999456ead5f2b1100070d","6a488d6c338ca8adbb1e0042910e4ac3fa62104fc209e579532b0590124d6cdf"},
     item_allocation::HookCheck::Entry::Nine,48},
    {"Participant.SelectionKeyProfile",{0x27ecd50,0x27f0630},0x21f,0x10e,SelectionKeyProfile,
     &SelectionKeyOriginal,&SelectionKeyStore,
     {"da0f91cce631caaaeff32418bcd0382deaaf1c34192e778f123b50687369cc9c","de78a36febc1f1cc71b477038f252d61ad2f276e2c58368c083c9f4aac927b38"},
     {"4452a2cb57bda26ca9de680b96544ea3e61b2aacde5dd0c3bd2092a05b1fd258","4452a2cb57bda26ca9de680b96544ea3e61b2aacde5dd0c3bd2092a05b1fd258"},
     item_allocation::HookCheck::Entry::Nine,17},
    {"Participant.SelectionDirectoryProfile",{0x27ed3c0,0x27f0ca0},0x1c2,0x1009,SelectionDirectoryProfile,
     &SelectionDirectoryOriginal,&SelectionDirectoryLookup,
     {"c2b42004b665d662ba0da499512ae8354a076825c52acc4693a5be04dccf35ca","46b72c338b8dd9c18bf653524fa6d24ac39ef462f10d3a5c39d6520a8b5096a9"},
     {"08acceadc5ac6c05a79faf22ece78366a49ea86e6923e7a975bde56cebbba4ab","ce86060b65de30e02e00cf6db72da0a10c9734915832caf699b113db75e8ec93"},
     item_allocation::HookCheck::Entry::Six,77},
    {"Participant.ThirdSetProfile",{0x6d55650,0xf72a210},0x64,0x2b,ThirdSetProfile,
     &ThirdSetOriginal,&ThirdSetInsert,
     {"a75a6912f74ef0ff617c0d510b002bd1c8aa9ef641327fb5f2d920ee00ec7158","bf9eb23e1833557a7d6ea04c807591d1510549a88f47edfb5c0ed2a04b4dd8e0"},
     {"e01f8496bb4b8c946a773431ff98b331dc894cc9609d555784256b5e27fc334a","23030ce2064034216149ec6069e12d3411c97bbe296c8e9d689c690b7136e920"},
     item_allocation::HookCheck::Entry::Eight,10,7}
};
}
