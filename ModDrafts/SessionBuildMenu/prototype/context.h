#pragma once
// Translates the host's place queries for the rules. No game addresses here.
#include "rules.h"
#include "place_api.h"

namespace scope {
inline const NmbPlaceApiV1* places{};

inline NmbPlaceSession current() {
    NmbPlaceSession out{sizeof out};
    // 0 is a valid participant, so an unknown one must be marked.
    if (places->session(&out) != NMB_PLACE_OK) out.participant = 0xFFFF;
    return out;
}
inline uint16_t cursor_area() { uint16_t area = 0; places->cursor_area(&area); return area; }
inline uint16_t tile_area(int32_t x, int32_t z) { uint16_t area = 0; places->tile_area(x, z, &area); return area; }
// Tree commands carry an index into the region asset.
inline uint32_t planter(uint16_t type) { uint32_t guid = 0; places->planter(type, &guid); return guid; }
// Rail commands carry no GUID. Vanilla takes the rail street of the session's region.
inline uint32_t rail() {
    uint32_t region = 0;
    if (places->region(&region) != NMB_PLACE_OK) return 0;
    return region == 114327 ? 119035 : 1010136; // Africa has its own rails
}

// Water and unknown islands still have a session, so session rules apply there.
inline Place place(uint16_t area) {
    Place out;
    NmbPlaceIsland island{sizeof island};
    if (places->island(area, &island) != NMB_PLACE_OK) {
        out.session = current().session_guid;
        return out;
    }
    out.session = island.session_guid;
    out.island.known = true;
    out.island.id = island.island;
    std::string path;
    // Rules are matched against ASCII file names, other characters never match.
    for (uint32_t i = 0; i < island.path_length; ++i) path += island.map_path[i] < 0x80 ? char(island.map_path[i]) : '?';
    out.island.path = normal_path(path);
    out.island.label = lower({island.label, island.label_length});
    return out;
}
}
