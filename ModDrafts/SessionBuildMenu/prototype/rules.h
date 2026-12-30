#pragma once
// Rules as plain data: no game access, so the same input gives the same answer on every peer.
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace scope {
struct Island {
    bool known = false;
    uint16_t id = 0;        // valid in one game only
    std::string path;       // normalized map file path
    std::string label;      // lower case, usually empty
};
struct Place {
    uint32_t session = 0;   // session asset GUID, 0 = unknown
    Island island;
};

inline std::string lower(std::string_view text) {
    std::string out(text);
    for (auto& c : out) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return out;
}
inline std::string normal_path(std::string_view text) {
    auto out = lower(text);
    std::replace(out.begin(), out.end(), '\\', '/');
    return out;
}
inline std::string_view stem(std::string_view path) {
    if (const auto slash = path.rfind('/'); slash != path.npos) path.remove_prefix(slash + 1);
    if (const auto dot = path.rfind('.'); dot != path.npos) path.remove_suffix(path.size() - dot);
    return path;
}

enum class Vote { None, Allow, Deny };
// The content of one file, or of several merged ones.
class Rules {
    enum class Key { Session, Path, Label, Id };
    struct Section {
        uint32_t session{};
        Key key{};
        std::string value;
        std::set<uint32_t> allow, deny;
        bool matches(const Island& island) const {
            if (!island.known) return false;
            switch (key) {
            case Key::Path: // A bare file name is enough, a full path must match completely.
                return value.find('/') != value.npos ? value == island.path : value == stem(island.path);
            case Key::Label: return !island.label.empty() && value == island.label;
            case Key::Id: return value == std::to_string(island.id);
            default: return false;
            }
        }
        bool same(const Section& other) const {
            return session == other.session && key == other.key && value == other.value;
        }
        std::string text() const {
            constexpr const char* names[]{"", " path=", " label=", " id="};
            return "[Session " + std::to_string(session) + names[int(key)] + value + "]";
        }
    };
    std::vector<Section> sections_;
    std::set<uint32_t> mentioned_, exclusive_;

    static std::string_view trim(std::string_view s) {
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
        return s;
    }
    static bool number(std::string_view s, uint32_t& out) {
        if (s.empty()) return false;
        uint64_t value = 0;
        for (const char c : s) {
            if (c < '0' || c > '9' || (value = value * 10 + unsigned(c - '0')) > UINT32_MAX) return false;
        }
        out = uint32_t(value);
        return out != 0;
    }
    Section& section(Section wanted) {
        for (auto& s : sections_) if (s.same(wanted)) return s;
        return sections_.emplace_back(std::move(wanted));
    }
    Section* open(std::string_view head, bool shipped) {
        // [Session 123], [Session 123 path=name], [Session 123 label=name], [Session 123 id=7]
        if (lower(head.substr(0, 8)) != "session ") return nullptr;
        head = trim(head.substr(8));
        const auto gap = head.find_first_of(" \t");
        Section next;
        if (!number(head.substr(0, gap), next.session)) return nullptr;
        if (gap != head.npos) {
            const auto selector = trim(head.substr(gap));
            const auto equal = selector.find('=');
            if (equal == selector.npos) return nullptr;
            const auto kind = lower(trim(selector.substr(0, equal)));
            const auto value = trim(selector.substr(equal + 1));
            if (value.empty()) return nullptr;
            if (kind == "path") {
                next.key = Key::Path;
                next.value = normal_path(value);
                if (next.value.find('/') == next.value.npos) next.value = std::string(stem(next.value));
            } else if (kind == "label") {
                next.key = Key::Label;
                next.value = lower(value);
            } else if (kind == "id") {
                uint32_t id;
                // The number is valid in one game only, so a mod cannot know it.
                if (shipped || !number(value, id) || id > 0x7F) return nullptr;
                next.key = Key::Id;
                next.value = std::to_string(id);
            } else return nullptr;
        }
        return &section(std::move(next));
    }
    template<class Match> Vote vote(uint32_t guid, Match match) const {
        auto result = Vote::None;
        for (const auto& s : sections_) if (match(s)) {
            if (s.deny.contains(guid)) return Vote::Deny; // independent of file order
            if (s.allow.contains(guid)) result = Vote::Allow;
        }
        return result;
    }
public:
    // An error rejects the whole file. Half a file would be hard to notice.
    // shipped: the file comes with a mod.
    bool parse(std::string_view text, std::string& error, bool shipped = false) {
        *this = {};
        if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);
        Section* current = nullptr;
        for (unsigned line = 1; !text.empty(); ++line) {
            const auto end = text.find('\n');
            auto row = text.substr(0, end);
            text.remove_prefix(end == text.npos ? text.size() : end + 1);
            row = trim(row.substr(0, row.find_first_of("#;")));
            if (row.empty()) continue;
            const auto fail = [&](const char* why) {
                *this = {};
                error = "line " + std::to_string(line) + ": " + why;
                return false;
            };
            if (row.front() == '[') {
                if (row.back() != ']' || !(current = open(trim(row.substr(1, row.size() - 2)), shipped))) return fail("bad section");
                continue;
            }
            const auto equal = row.find('=');
            if (!current || equal == row.npos) return fail("expected key = GUID, GUID inside a section");
            const auto key = lower(trim(row.substr(0, equal)));
            if (key != "allow" && key != "deny" && key != "exclusive") return fail("unknown key");
            auto list = row.substr(equal + 1);
            for (;;) {
                const auto comma = list.find(',');
                uint32_t guid;
                if (!number(trim(list.substr(0, comma)), guid)) return fail("bad GUID");
                (key == "deny" ? current->deny : current->allow).insert(guid);
                if (current->deny.contains(guid) && current->allow.contains(guid)) return fail("GUID both allowed and denied");
                if (key == "exclusive") exclusive_.insert(guid);
                mentioned_.insert(guid);
                if (comma == list.npos) break;
                list.remove_prefix(comma + 1);
            }
        }
        error.clear();
        return true;
    }
    bool empty() const { return mentioned_.empty(); }
    bool mentions(uint32_t guid) const { return mentioned_.contains(guid); }
    void merge(const Rules& other) {
        for (const auto& s : other.sections_) {
            auto& own = section({s.session, s.key, s.value, {}, {}});
            own.allow.insert(s.allow.begin(), s.allow.end());
            own.deny.insert(s.deny.begin(), s.deny.end());
        }
        mentioned_.insert(other.mentioned_.begin(), other.mentioned_.end());
        exclusive_.insert(other.exclusive_.begin(), other.exclusive_.end());
    }
    // Buildings that this file allows and the other one denies in the same section.
    std::vector<std::string> conflicts(const Rules& other) const {
        std::vector<std::string> out;
        for (const auto& s : sections_) for (const auto& o : other.sections_) if (s.same(o))
            for (auto g : s.allow) if (o.deny.contains(g)) out.push_back(std::to_string(g) + " in " + s.text());
        return out;
    }
    // Island rule, then session rule, then exclusivity. None: no rule applies.
    Vote decide(uint32_t guid, const Place& place) const {
        if (!place.session || !mentions(guid)) return Vote::None;
        auto v = vote(guid, [&](const Section& s) {
            return s.key != Key::Session && s.session == place.session && s.matches(place.island); });
        if (v == Vote::None) v = vote(guid, [&](const Section& s) {
            return s.key == Key::Session && s.session == place.session; });
        if (v != Vote::None) return v;
        return exclusive_.contains(guid) && place.island.known ? Vote::Deny : Vote::None;
    }
    // Deny only if no island of the session can allow the building.
    Vote decide_everywhere(uint32_t guid, uint32_t session) const {
        if (!session || !mentions(guid)) return Vote::None;
        for (const auto& s : sections_)
            if (s.key != Key::Session && s.session == session && s.allow.contains(guid)) return Vote::Allow;
        const auto v = vote(guid, [&](const Section& s) { return s.key == Key::Session && s.session == session; });
        return v == Vote::None && exclusive_.contains(guid) ? Vote::Deny : v;
    }
    // Lets players compare their files in the log.
    uint64_t fingerprint() const {
        std::map<std::string, std::pair<std::set<uint32_t>, std::set<uint32_t>>> sorted;
        for (const auto& s : sections_)
            sorted[std::to_string(s.session) + "|" + std::to_string(int(s.key)) + "|" + s.value] = {s.allow, s.deny};
        std::ostringstream text;
        for (const auto& [name, lists] : sorted) {
            text << name << ":";
            for (auto g : lists.first) text << "+" << g;
            for (auto g : lists.second) text << "-" << g;
        }
        for (auto g : exclusive_) text << "!" << g;
        uint64_t hash = 0xcbf29ce484222325;
        for (const unsigned char c : text.str()) hash = (hash ^ c) * 0x100000001b3;
        return hash;
    }
};

// The player's own file wins wherever it says something. Mods decide the rest.
struct Ruleset {
    Rules mods, own;
    bool mentions(uint32_t guid) const { return own.mentions(guid) || mods.mentions(guid); }
    bool denied(uint32_t guid, const Place& place) const {
        const auto v = own.decide(guid, place);
        return (v == Vote::None ? mods.decide(guid, place) : v) == Vote::Deny;
    }
    bool denied_everywhere(uint32_t guid, uint32_t session) const {
        const auto v = own.decide_everywhere(guid, session);
        return (v == Vote::None ? mods.decide_everywhere(guid, session) : v) == Vote::Deny;
    }
    uint64_t fingerprint() const { return mods.fingerprint() * 0x100000001b3 ^ own.fingerprint(); }
};
}
