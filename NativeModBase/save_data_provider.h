#pragma once

#include "delivery.h"
#include "event_scope.h"
#include "policies.h"
#include "save_data_filedb.h"

#include <memory>
#include <optional>
#include <set>
#include <thread>

namespace nmb::save_data {

struct Snapshot {
    uint64_t generation, id;
    // Missing omits the attribute. Unreadable means no safe bytes to emit.
    FieldStatus field;
    std::vector<uint8_t> bytes;
    bool budget_rejected = false;
};

class Provider;

// Keep exactly one of these with the concrete native request. Only the
// returned shared_ptr<const Snapshot> may leave the owner thread.
class SaveRequest {
public:
    SaveRequest(const SaveRequest&) = delete;
    SaveRequest& operator=(const SaveRequest&) = delete;
    bool belongs_to(uint64_t generation) const noexcept {
        return id_ && generation && generation_ == generation;
    }
private:
    friend class Provider;
    SaveRequest(const Provider* owner, uint64_t generation, uint64_t id)
        : owner_(owner), generation_(generation), id_(id) {}
    const Provider* owner_;
    uint64_t generation_, id_;
    bool attempted_ = false;
    std::shared_ptr<const Snapshot> snapshot_;
};

// Single serialized host owner. The adapter supplies the verified native
// request lifetime, session tickets and positive post-consumption signals.
// The provider never consults game memory, filenames or the selected world.
class Provider {
public:
    using Dispatch = uint32_t (*)(const char*, const void*, uint32_t) noexcept;
    Provider(Policies& policies, Dispatch dispatch)
        : policies_(policies), dispatch_(dispatch), owner_(std::this_thread::get_id()) {}
    Provider(const Provider&) = delete;
    Provider& operator=(const Provider&) = delete;

    uint64_t accept_load() noexcept {
        if (!available()) return 0;
        pending_ = {};
        return pending_.world.generation = next_id();
    }

    // Called after the actual scoped read. A fresh world explicitly stages
    // Missing. A skipped parse must abort, never synthesize an absent field.
    bool stage(uint64_t token, FieldStatus status, std::span<const uint8_t> bytes,
               std::span<const uint64_t> required) noexcept {
        if (!matches(token)) return false;
        if (pending_.staged || required.empty() || bytes.size() > MaxEnvelopeBytes ||
            (status != FieldStatus::Present && !bytes.empty())) return discard();
        try {
            for (const auto ticket : required)
                if (!ticket || !pending_.remaining.insert(ticket).second) return discard();
            auto& world = pending_.world;
            world.field = status;
            switch (status) {
            case FieldStatus::Missing: break;
            case FieldStatus::Unreadable: world.unreadable = true; break;
            case FieldStatus::Present:
                // Preserve an opaque future envelope without inventing a
                // namespace map or allowing older consumers to overwrite it.
                world.unreadable = !Decode(bytes, world.records);
                world.bytes.assign(bytes.begin(), bytes.end());
                break;
            default: return discard();
            }
            pending_.staged = true;
            return true;
        } catch (...) { return discard(); }
    }

    bool consumed(uint64_t token, uint64_t ticket, bool started) noexcept {
        if (!matches(token)) return false;
        if (!pending_.staged || !started || !pending_.remaining.erase(ticket)) return discard();
        return true;
    }

    void abort_load(uint64_t token) noexcept {
        if (matches(token)) pending_ = {};
    }

    bool retire(uint64_t generation) noexcept {
        if (!available() || !generation || active_.generation != generation) return false;
        active_ = {};
        return true;
    }

    bool commit(uint64_t token) noexcept {
        if (!matches(token) || active_.generation || !pending_.staged ||
            !pending_.remaining.empty()) return false;
        EventScope scope(NMB_CAP_SAVE_DATA);
        if (!scope) return false;
        Busy busy(busy_);
        active_ = std::move(pending_.world);
        pending_ = {};
        notify(0, nullptr);
        return true;
    }

    SaveRequest admit_save() const noexcept {
        const auto generation = available() ? active_.generation : 0;
        return SaveRequest(this, generation, generation ? next_id() : 0);
    }

    std::shared_ptr<const Snapshot> before_jobs(SaveRequest& request) noexcept {
        if (!available() || request.owner_ != this || !request.id_) return {};
        if (request.attempted_) return request.snapshot_;
        request.attempted_ = true;
        if (request.generation_ != active_.generation) return {};
        EventScope scope(NMB_CAP_SAVE_DATA);
        if (!scope) return {};
        const bool observe = policies_.wants(NMB_CAP_BEFORE_SAVE_JOBS);
        if (observe) {
            // DispatchPolicy enters its own scope. If it would suppress
            // this event, do not orphan the matching capture callbacks.
            EventScope probe(NMB_CAP_BEFORE_SAVE_JOBS);
            if (!dispatch_ || !probe) return {};
        }
        Busy busy(busy_);
        try {
            auto result = std::make_shared<Snapshot>(Snapshot{
                active_.generation, request.id_, active_.field, active_.bytes});
            Records edits = active_.records;
            const NmbBeforeSaveJobs event{sizeof event, 0, active_.generation, request.id_};
            if (observe) dispatch_(NMB_CAP_BEFORE_SAVE_JOBS, &event, sizeof event);
            notify(request.id_, &edits);
            if (edits != active_.records) {
                // A shared budget cannot be assigned by callback order.
                // Reject the whole edit set and retain the original field.
                if (Encode(edits, result->bytes)) result->field = FieldStatus::Present;
                else result->budget_rejected = true;
            }
            request.snapshot_ = std::move(result);
        } catch (...) { return {}; }
        return request.snapshot_;
    }

private:
    struct World {
        uint64_t generation = 0;
        FieldStatus field = FieldStatus::Missing;
        bool unreadable = false;
        Records records;
        std::vector<uint8_t> bytes;
    };
    struct Pending {
        World world;
        std::set<uint64_t> remaining;
        bool staged = false;
    };
    struct Busy {
        bool& flag;
        explicit Busy(bool& value) : flag(value) { flag = true; }
        ~Busy() { flag = false; }
    };
    static uint64_t next_id() noexcept {
        static std::atomic<uint64_t> id{0};
        auto value = id.load();
        while (value != UINT64_MAX)
            if (id.compare_exchange_weak(value, value + 1)) return value + 1;
        return 0;
    }
    bool available() const noexcept {
        return owner_ == std::this_thread::get_id() && delivery_active() && !busy_;
    }
    bool matches(uint64_t token) const noexcept {
        return available() && token && token == pending_.world.generation;
    }
    bool discard() noexcept { pending_ = {}; return false; }

    void notify(uint64_t snapshot, Records* edits) noexcept {
        policies_.visit_save_data([&](const std::string& id, NmbSaveDataLoad load,
            NmbSaveDataCapture capture, void* user) -> const char* {
            const auto it = active_.records.find(id);
            const Record* source = it == active_.records.end() ? nullptr : &it->second;
            std::vector<uint8_t> input;
            if (source) input = source->bytes;
            const uint32_t status = active_.unreadable ? NMB_SAVE_DATA_UNREADABLE :
                source ? NMB_SAVE_DATA_PRESENT : NMB_SAVE_DATA_MISSING;
            const NmbSaveDataRecord expected{sizeof expected, status, active_.generation,
                source ? source->version : 0, static_cast<uint32_t>(input.size()),
                input.empty() ? nullptr : input.data(), snapshot};
            auto view = expected;
            uint32_t size = 0, version = 0, action = NMB_SAVE_DATA_KEEP;
            std::vector<uint8_t> output;
            if (edits) {
                output.resize(NMB_SAVE_DATA_MAX_MODULE_BYTES);
                action = capture(&view, output.data(), NMB_SAVE_DATA_MAX_MODULE_BYTES,
                                 &size, &version, user);
            } else load(&view, user);

            if (view.size != expected.size || view.status != expected.status ||
                view.world_generation != expected.world_generation || view.snapshot_id != snapshot ||
                view.payload != expected.payload || view.payload_size != expected.payload_size ||
                view.payload_version != expected.payload_version || (source && input != source->bytes))
                return "mutated save data input";
            if (!edits) return nullptr;
            if (action != NMB_SAVE_DATA_REPLACE && (size || version)) return "unexpected save data output";
            if (action == NMB_SAVE_DATA_KEEP) return nullptr;
            if (active_.unreadable) return "cannot edit unreadable save data";
            if (action == NMB_SAVE_DATA_DELETE) edits->erase(id);
            else if (action == NMB_SAVE_DATA_REPLACE && version && size <= output.size()) {
                // Copy only the declared prefix. The consumer never sees a
                // pointer into a published record or a worker snapshot.
                edits->insert_or_assign(id, Record{version, {output.begin(), output.begin() + size}});
            } else return "invalid save data capture";
            return nullptr;
        });
    }

    Policies& policies_;
    Dispatch dispatch_;
    const std::thread::id owner_;
    bool busy_ = false;
    World active_;
    Pending pending_;
};

} // namespace nmb::save_data
