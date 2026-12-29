#pragma once
#include "difficulty_menu.h"
#include <array>
#include <charconv>
#include <cstring>
#include <optional>
#include <string_view>
#include <vector>

namespace c2::xml {
// Non-owning, synchronous view. Only the integer IDs leave the XML call.
struct Node {
    void* reserved;
    const char* name;
    const char* value;
    int type;
    int pad;
    const Node* child;
    const Node* next;
};
static_assert(offsetof(Node,name)==8 && offsetof(Node,value)==16 &&
    offsetof(Node,type)==24 && offsetof(Node,child)==32 && offsetof(Node,next)==40);
inline const Node* find(const Node* n,std::string_view key) {
    for (auto p=n?n->child:nullptr;p;p=p->next)
        if (p->name && key==p->name) return p;
    return nullptr;
}
inline std::optional<uint32_t> number(const Node* n) {
    if (!n || n->type!=-1 || !n->value || n->child) return {};
    std::string_view s(n->value);
    constexpr auto spaces=" \r\n\t";
    auto first=s.find_first_not_of(spaces);
    if (first==s.npos) return {};
    auto begin=s.data()+first,end=s.data()+s.find_last_not_of(spaces)+1;
    uint32_t v{};
    auto [p,ec]=std::from_chars(begin,end,v);
    if (ec!=std::errc{} || p!=end || v>INT32_MAX) return {};
    return v;
}
struct Row {
    std::vector<uint32_t> names;
    int initial{};
    const char* error="missing description";
    menu::Choice choice() const { return {names,initial}; }
};
inline bool repeated(const Node* entry) {
    for (auto p=entry->next;p;p=p->next)
        if (p->name && !std::strcmp(p->name,entry->name)) return true;
    return false;
}
inline Row invalid(const char* reason) { return {{},0,reason}; }
inline Row parse(const Node* description) {
    if (!description) return {};
    if (repeated(description)) return invalid("duplicate ModN");
    Row row;
    auto values=find(description,"Choices");
    if (!values) return invalid("missing Choices");
    if (repeated(values)) return invalid("duplicate Choices");
    if (auto def=find(description,"DefaultIndex")) {
        auto n=number(def);
        if (!n || repeated(def)) return invalid("invalid or duplicate DefaultIndex");
        row.initial=int(*n);
    }
    // Never discard an item and shift persisted indices.
    for (auto it=values->child;it;it=it->next) {
        if (!it->name || std::strcmp(it->name,"Item")) return invalid("expected Choices/Item");
        if (row.names.size()>=32768) return invalid("too many choices");
        auto label=find(it,"ValueName");
        auto id=number(label);
        if (!id || !*id || repeated(label)) return invalid("invalid or duplicate ValueName");
        row.names.push_back(*id);
    }
    if (row.names.empty()) return invalid("empty Choices");
    if (size_t(row.initial)>=row.names.size()) return invalid("DefaultIndex outside Choices");
    row.error=nullptr;
    return row;
}
using Catalog=std::array<Row,menu::slots>;
inline Catalog read(const Node* settings) {
    Catalog result;
    if (auto all=find(settings,"Descriptions")) {
        const bool duplicate=repeated(all);
        for (int i=0;i<menu::slots;i++) {
            char name[16]="Mod";
            std::to_chars(name+3,name+sizeof name-1,i+1);
            result[i]=duplicate?invalid("duplicate Descriptions"):parse(find(all,name));
        }
    }
    return result;
}
}
