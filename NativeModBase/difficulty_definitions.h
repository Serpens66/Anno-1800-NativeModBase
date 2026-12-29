#pragma once
#include "difficulty_xml.h"
#include <map>
#include <memory>
#include <mutex>

namespace c2::xml {
// Called only while the registry is pinned. An address alone is not a lifetime.
class Properties {
public:
    using Handle=std::shared_ptr<const Catalog>;
private:
    struct Instance { Handle data; uint64_t serial=0; };
    uint64_t last=0;
    mutable std::mutex guard;
    std::map<const void*,Instance> instances;
public:
    // Called after construction, including construction inside Clone.
    void construct(const void* property) {
        if (!property) return;
        std::lock_guard lock(guard);
        instances.insert_or_assign(property,Instance{});
    }
    void destroy(const void* property) {
        std::lock_guard lock(guard);
        instances.erase(property);
    }
    void reset(const void* property,uint64_t continuing=0) {
        std::lock_guard lock(guard);
        auto it=instances.find(property);
        if (it!=instances.end()) {
            it->second.data.reset();
            if (it->second.serial!=continuing) it->second.serial=0;
        }
    }
    // Parse into local storage. Publish only after the XML reader's own Reset.
    uint64_t begin(const void* property) {
        std::lock_guard lock(guard);
        auto it=instances.find(property);
        if (it==instances.end()) return 0;
        it->second.data.reset();
        return it->second.serial=last==UINT64_MAX?0:++last;
    }
    bool publish(const void* property,uint64_t serial,Handle parsed) {
        std::lock_guard lock(guard);
        auto it=instances.find(property);
        if (!serial || it==instances.end() || it->second.serial!=serial) return false;
        it->second.serial=0;
        it->second.data=std::move(parsed);
        return bool(it->second.data);
    }
    Handle get(const void* property) const {
        std::lock_guard lock(guard);
        auto it=instances.find(property);
        return it==instances.end()?nullptr:it->second.data;
    }
    // Clone returns a new object. Keep a distinct identity even for identical choices.
    bool clone(const void* dest,const void* source,const Handle& original) {
        if (!dest || dest==source) return false;
        std::lock_guard lock(guard);
        auto a=instances.find(source),b=instances.find(dest);
        if (b==instances.end()) return false;
        b->second={};
        if (!original || a==instances.end() || original!=a->second.data) return false;
        b->second.data=std::make_shared<const Catalog>(*original);
        return true;
    }
};
}
