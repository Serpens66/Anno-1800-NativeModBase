#pragma once
#include <cstdint>
#include <span>
#include <cstring>

// Menu provider. The caller pins the XML definition and the
// matching setup independently. No pointers to either are retained.
namespace c2::menu {
inline constexpr int first=33, slots=66, absent=-1;
constexpr bool custom(int ordinal) { return ordinal>=first && ordinal<first+slots; }
struct Choice {
    std::span<const std::uint32_t> names;
    int defaultIndex;
};
constexpr bool defined(int ordinal, Choice choice) {
    // Limit of the signed WORD path, not a claim about visible UI capacity.
    if (!custom(ordinal) || choice.names.empty() || choice.names.size()>32768 ||
        choice.defaultIndex<0 || static_cast<unsigned>(choice.defaultIndex)>=choice.names.size()) return false;
    for (auto id:choice.names) if (!id) return false;
    return true;
}
constexpr bool valid(int ordinal, Choice choice, int value) {
    return defined(ordinal,choice) && value>=0 && static_cast<unsigned>(value)<choice.names.size();
}
// Only a genuinely absent selection in a new editable setup may use the default.
constexpr int get(int ordinal, Choice choice, int stored) {
    const int index=stored==absent?choice.defaultIndex:stored;
    return valid(ordinal,choice,index)?index:absent;
}
constexpr int loaded(int ordinal, Choice choice, int stored) {
    return valid(ordinal,choice,stored)?stored:absent;
}
struct Display {
    std::uint32_t description, infoTip;
    bool inverted, fixedCampaign, fixedCreative;
    constexpr bool locked(bool campaign,bool creative) const {
        return (campaign && fixedCampaign) || (creative && fixedCreative);
    }
};
enum class Change { Invalid, Locked, Same, Updated };
constexpr Change set(int ordinal, Choice choice, int& stored, int requested, bool locked) {
    if (!valid(ordinal,choice,requested)) return Change::Invalid;
    if (locked) return Change::Locked;
    if (requested==get(ordinal,choice,stored)) return Change::Same;
    stored=requested;
    return Change::Updated;
}

// Both scene consumers require a complete ordered vector. In particular,
// the summary indexes even an empty vector. Preflight *before* admitting a
// row. On an unexpected lookup failure the caller must suppress the row.
template<class Lookup>
bool ready(int ordinal, Choice choice, Display row, Lookup& lookup) {
    // InfoTip names an asset, not a localized string. Qualify it separately.
    if (!defined(ordinal,choice) || !row.description || !row.infoTip ||
        !lookup(row.description)) return false;
    for (auto id:choice.names) if (!lookup(id)) return false;
    return true;
}
struct Vector { void* begin; void* end; void* limit; };
static_assert(sizeof(Vector)==24);
struct Strings {
    void (*clear)(Vector*);
    void (*append)(Vector*,const void*);
};
template<class Lookup>
bool list(int ordinal, Choice choice, Display row, Lookup& lookup, Strings ops, Vector& out) {
    if (!ops.clear || !ops.append || !ready(ordinal,choice,row,lookup)) return false;
    ops.clear(&out);
    // Keep XML indices. The UI which takes inversion gets it separately.
    for (auto id:choice.names) {
        const auto* text=lookup(id);
        if (!text) {
            ops.clear(&out);
            return false;
        }
        ops.append(&out,text);
    }
    return true;
}

// Selected only after the external SHA-256 gate, for the current text context.
// No cache across a language or scene reload. The return is borrowed.
struct Engine {
    unsigned char* image;
    bool steam;
    Strings strings() const {
        return {reinterpret_cast<decltype(Strings::clear)>(image+0xabc00),
                reinterpret_cast<decltype(Strings::append)>(image+0x7b3e0)};
    }
    const void* operator()(std::uint32_t id) const {
        using Current=unsigned char*(*)();
        using Lookup=const void*(*)(void*,std::uint32_t,bool);
        if (!id || !image) return nullptr;
        // The text resolver dereferences the global remap owner unconditionally.
        const void* owner{};
        std::memcpy(&owner,image+(steam?0x62da320:0x62d5050),sizeof owner);
        if (!owner) return nullptr;
        auto* context=reinterpret_cast<Current>(image+(steam?0x232830:0x22f440))();
        // Vanilla's true flag can synthesize "TextID ... Added".
        return context?reinterpret_cast<Lookup>(image+(steam?0x40285e0:0x4024d00))(context+0x30,id,false):nullptr;
    }
};
}
