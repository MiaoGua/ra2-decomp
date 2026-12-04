// SPDX-License-Identifier: GPL-3.0-or-later
#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "ra2_ext_host.h"
#include "aircraft.h"
#include "building.h"
#include "bullet.h"
#include "cell.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "mouse.h"
#include "mt_runtime.h"
#include "scenario.h"
#include "session.h"
#include "unit.h"
#include <algorithm>
#include <bit>
#include <limits>
#include <tuple>

namespace {

constexpr uint32_t slot_mask = 0x00ffffffu;
constexpr uint32_t damage_event = RA2_EXT_EVENT_MASK(RA2_EXT_ON_DAMAGE);
constexpr uint32_t destroy_event = RA2_EXT_EVENT_MASK(RA2_EXT_ON_DESTROY);

uint32_t Scenario_Rng_Seed()
{
    const uint32_t seed = 0x6D2B79F5u + static_cast<uint32_t>(Seed);
    return seed ? seed : 1u;
}
constexpr int unknown_collection_index = INT_MAX;

bool Valid_House(int id)
{
    return static_cast<unsigned>(id) < RA2_EXT_MAX_HOUSES;
}

uint32_t Cell_Key(CellClass const & cell)
{
    return (uint32_t(uint16_t(cell.CellID.Y)) << 16) | uint16_t(cell.CellID.X);
}

RA2ExtEntityKind Entity_Kind(AbstractClass const & entity)
{
    switch (entity.Fetch_RTTI()) {
        case RTTI_HOUSE: return RA2_EXT_HOUSE;
        case RTTI_UNIT: return RA2_EXT_UNIT;
        case RTTI_INFANTRY: return RA2_EXT_INFANTRY;
        case RTTI_BUILDING: return RA2_EXT_BUILDING;
        case RTTI_AIRCRAFT: return RA2_EXT_AIRCRAFT;
        case RTTI_BULLET: return RA2_EXT_BULLET;
        case RTTI_CELL: return RA2_EXT_CELL;
        default: return RA2_EXT_INVALID;
    }
}

bool Techno_Kind(RA2ExtEntityKind kind)
{
    return kind >= RA2_EXT_UNIT && kind <= RA2_EXT_AIRCRAFT;
}

bool Object_Kind(RA2ExtEntityKind kind)
{
    return Techno_Kind(kind) || kind == RA2_EXT_BULLET;
}

bool Live(RA2ExtEntityKind kind, AbstractClass const & entity)
{
    if (!Object_Kind(kind)) return true;
    auto & object = static_cast<const ObjectClass &>(entity);
    return object.IsActive && !object.IsInLimbo && (!Techno_Kind(kind) || object.Strength > 0);
}

template<class V>
int Locate(V const & collection, int count, const AbstractClass * object, int hint)
{
    if (hint >= 0 && hint < count && collection[hint] == object) return hint;
    for (int i = 0; i < count; ++i) {
        if (collection[i] == object) return i;
    }
    return -1;
}

int Collection_Index(RA2ExtEntityKind kind, const AbstractClass * object, int hint)
{
    switch (kind) {
        case RA2_EXT_HOUSE: return Locate(Houses, Houses.Count(), object, hint);
        case RA2_EXT_UNIT: return Locate(Units, Units.Count(), object, hint);
        case RA2_EXT_INFANTRY: return Locate(Infantry, Infantry.Count(), object, hint);
        case RA2_EXT_BUILDING: return Locate(Buildings, Buildings.Count(), object, hint);
        case RA2_EXT_AIRCRAFT: return Locate(Aircraft, Aircraft.Count(), object, hint);
        case RA2_EXT_BULLET: return Locate(Bullets, Bullets.Count(), object, hint);
        case RA2_EXT_CELL: return Locate(Map.Array, Map.Array.Length(), object, hint);
        default: return -1;
    }
}

RA2ExtEntityKind Handle_Kind(RA2ExtHandle handle)
{
    return static_cast<uint32_t>(handle) >> 24;
}

} // namespace

std::atomic<bool> RA2ExtHost::game_has_extended_alliances_{false};

RA2ExtHost::RA2ExtHost() : rng_state_(Scenario_Rng_Seed()) {}

RA2ExtHost & RA2ExtHost::Game()
{
    static RA2ExtHost host;
    return host;
}

void RA2ExtHost::Configure_From_INI(INIClass const & ini)
{
    const auto config = MTRuntime::Read_Extension_Config(ini);
    Game().Set_Extended_Houses(config.extended_houses);
    Game().Set_Fuel_Budget(config.fuel_budget);
}

RA2ExtHandle RA2ExtHost::Bind_Entity(uint32_t slot, AbstractClass & entity)
{
    const auto kind = Entity_Kind(entity);
    if (kind == RA2_EXT_INVALID || slot > slot_mask || !Live(kind, entity)) return 0;
    return Bind((kind << 24) | slot, entity, Collection_Index(kind, &entity, static_cast<int>(slot)));
}

RA2ExtHandle RA2ExtHost::Bind(uint32_t key, AbstractClass & entity, int collection_index)
{
    auto existing = entities_.find(key);
    if (existing != entities_.end() && existing->second.object == &entity && existing->second.engine_id == entity.ID) {
        existing->second.collection_index = collection_index;
        return existing->second.handle;
    }
    if (last_serial_ == UINT32_MAX) return 0;
    Invalidate_Entity(entity);
    Invalidate_Entity(key >> 24, key & slot_mask);
    const auto handle = (static_cast<uint64_t>(++last_serial_) << 32) | key;
    const int strength = Object_Kind(key >> 24) ? static_cast<ObjectClass &>(entity).Strength : 0;
    entities_.emplace(key, Entity{&entity, handle, entity.ID, strength, collection_index, false});
    keys_[&entity] = key;
    return handle;
}

void RA2ExtHost::Invalidate_Entity(RA2ExtEntityKind kind, uint32_t slot)
{
    if (kind < RA2_EXT_HOUSE || kind > RA2_EXT_CELL || slot > slot_mask) return;
    const auto it = entities_.find((kind << 24) | slot);
    if (it != entities_.end()) {
        keys_.erase(it->second.object);
        entities_.erase(it);
    }
}

RA2ExtHandle RA2ExtHost::Bind_Available(RA2ExtEntityKind kind, AbstractClass & entity, int collection_index)
{
    const uint32_t base = kind << 24;
    const uint32_t start = static_cast<uint32_t>(entity.ID) & slot_mask;
    uint32_t slot = start;
    do {
        if (!entities_.contains(base | slot)) return Bind(base | slot, entity, collection_index);
        slot = (slot + 1) & slot_mask;
    } while (slot != start);
    return 0;
}

void RA2ExtHost::Invalidate_Entity(AbstractClass const & entity)
{
    const auto it = keys_.find(&entity);
    if (it != keys_.end()) {
        entities_.erase(it->second);
        keys_.erase(it);
    }
}

RA2ExtResult RA2ExtHost::Resolve_Handle(RA2ExtHandle handle, AbstractClass *& entity) const
{
    entity = nullptr;
    if (terminal_snapshot_ && handle == terminal_handle_) return RA2_EXT_ERR_STALE_HANDLE;
    const auto it = entities_.find(static_cast<uint32_t>(handle));
    if (it == entities_.end() || it->second.handle != handle) return RA2_EXT_ERR_STALE_HANDLE;
    const auto & entry = it->second;
    const auto kind = Handle_Kind(handle);
    if (handle == terminal_handle_) {
        entity = entry.object;
        return RA2_EXT_OK;
    }
    if (entry.collection_index >= 0 && Collection_Index(kind, entry.object, entry.collection_index) < 0) {
        return RA2_EXT_ERR_STALE_HANDLE;
    }
    if (entry.engine_id != entry.object->ID || Entity_Kind(*entry.object) != kind || !Live(kind, *entry.object)) {
        return RA2_EXT_ERR_STALE_HANDLE;
    }
    entity = entry.object;
    return RA2_EXT_OK;
}

RA2ExtHandle RA2ExtHost::Handle_Of(AbstractClass const * entity) const
{
    const auto it = keys_.find(entity);
    if (it == keys_.end()) return 0;
    const auto handle = entities_.at(it->second).handle;
    AbstractClass * resolved;
    return Resolve_Handle(handle, resolved) == RA2_EXT_OK ? handle : 0;
}

RA2ExtResult RA2ExtHost::Read_Property(RA2ExtHandle handle, RA2ExtProperty prop, int64_t & value) const
{
    if (terminal_snapshot_ && handle == terminal_handle_) {
        if (prop >= terminal_snapshot_->properties.size() || !(terminal_snapshot_->readable & (1u << prop))) {
            return RA2_EXT_ERR_INVALID_PROPERTY;
        }
        value = terminal_snapshot_->properties[prop];
        return RA2_EXT_OK;
    }
    AbstractClass * entity;
    if (Resolve_Handle(handle, entity) != RA2_EXT_OK) return RA2_EXT_ERR_STALE_HANDLE;
    return Read_Entity_Property(entity, Handle_Kind(handle), prop, value);
}

RA2ExtResult RA2ExtHost::Read_Entity_Property(AbstractClass * entity, RA2ExtEntityKind kind,
    RA2ExtProperty prop, int64_t & value) const
{
    if (prop == RA2_EXT_PROP_HOUSE_CREDITS && kind == RA2_EXT_HOUSE) {
        value = static_cast<HouseClass *>(entity)->Credits;
    } else if (prop == RA2_EXT_PROP_OWNER_HANDLE && Techno_Kind(kind)) {
        value = std::bit_cast<int64_t>(Handle_Of(static_cast<TechnoClass *>(entity)->House));
    } else if (prop == RA2_EXT_PROP_MISSION && Techno_Kind(kind)) {
        value = static_cast<TechnoClass *>(entity)->Get_Mission();
    } else if (prop >= RA2_EXT_PROP_COORD_X && prop <= RA2_EXT_PROP_COORD_Z &&
               (Object_Kind(kind) || kind == RA2_EXT_CELL)) {
        const Coord coord = kind == RA2_EXT_CELL ? entity->As_Coord() : static_cast<ObjectClass *>(entity)->Get_Coord();
        value = prop == RA2_EXT_PROP_COORD_X ? coord.X : prop == RA2_EXT_PROP_COORD_Y ? coord.Y : coord.Z;
    } else if (prop == RA2_EXT_PROP_STRENGTH && Object_Kind(kind)) {
        value = static_cast<ObjectClass *>(entity)->Strength;
    } else if (prop == RA2_EXT_PROP_MAX_STRENGTH && Object_Kind(kind)) {
        const auto * type = static_cast<ObjectClass *>(entity)->Class_Of();
        if (!type) return RA2_EXT_ERR_INVALID_PROPERTY;
        value = type->MaxStrength;
    } else {
        return RA2_EXT_ERR_INVALID_PROPERTY;
    }
    return RA2_EXT_OK;
}

RA2ExtResult RA2ExtHost::Validate_Property_Write(RA2ExtHandle handle, RA2ExtProperty prop, int64_t value) const
{
    if (handle && handle == terminal_handle_) return RA2_EXT_ERR_PERMISSION_DENIED;
    int64_t previous;
    const auto status = Read_Property(handle, prop, previous);
    if (status != RA2_EXT_OK) return status;
    if (prop != RA2_EXT_PROP_STRENGTH && prop != RA2_EXT_PROP_HOUSE_CREDITS) return RA2_EXT_ERR_PERMISSION_DENIED;
    if (value < 0 || value > INT32_MAX || (prop == RA2_EXT_PROP_STRENGTH && value == 0)) {
        return RA2_EXT_ERR_INVALID_ARGUMENT;
    }
    return RA2_EXT_OK;
}

RA2ExtResult RA2ExtHost::Write_Property(RA2ExtHandle handle, RA2ExtProperty prop, int64_t value)
{
    const auto status = Validate_Property_Write(handle, prop, value);
    if (status != RA2_EXT_OK) return status;
    auto & entry = entities_.at(static_cast<uint32_t>(handle));
    if (prop == RA2_EXT_PROP_STRENGTH) {
        static_cast<ObjectClass *>(entry.object)->Strength = static_cast<int>(value);
        entry.strength = static_cast<int>(value);
    } else {
        static_cast<HouseClass *>(entry.object)->Credits = static_cast<int>(value);
    }
    return RA2_EXT_OK;
}

RA2ExtResult RA2ExtHost::House_IDs(RA2ExtHandle from, RA2ExtHandle to, int & source_id, int & target_id) const
{
    AbstractClass * source;
    AbstractClass * target;
    if (Resolve_Handle(from, source) != RA2_EXT_OK || Resolve_Handle(to, target) != RA2_EXT_OK) {
        return RA2_EXT_ERR_STALE_HANDLE;
    }
    if (Handle_Kind(from) != RA2_EXT_HOUSE || Handle_Kind(to) != RA2_EXT_HOUSE) return RA2_EXT_ERR_INVALID_ARGUMENT;
    source_id = static_cast<HouseClass *>(source)->HeapID;
    target_id = static_cast<HouseClass *>(target)->HeapID;
    return RA2_EXT_OK;
}

RA2ExtResult RA2ExtHost::Read_Alliance(RA2ExtHandle from, RA2ExtHandle to, bool & allied) const
{
    int source, target;
    const auto status = House_IDs(from, to, source, target);
    if (status == RA2_EXT_OK) allied = Is_Ally(source, target);
    return status;
}

RA2ExtResult RA2ExtHost::Validate_Alliance_Write(RA2ExtHandle from, RA2ExtHandle to, bool allied) const
{
    if (terminal_handle_ && (from == terminal_handle_ || to == terminal_handle_)) return RA2_EXT_ERR_PERMISSION_DENIED;
    int source, target;
    const auto status = House_IDs(from, to, source, target);
    if (status != RA2_EXT_OK) return status;
    const int limit = extended_ ? RA2_EXT_MAX_HOUSES : 32;
    if (source < 0 || source >= limit || target < 0 || target >= limit || (!allied && source == target)) {
        return RA2_EXT_ERR_INVALID_ARGUMENT;
    }
    if (this == &Game() && Is_Ally(source, target) != allied) {
        auto * a = static_cast<HouseClass *>(entities_.at(static_cast<uint32_t>(from)).object);
        auto * b = static_cast<HouseClass *>(entities_.at(static_cast<uint32_t>(to)).object);
        if (!a->Class || !b->Class || (allied && !a->Is_Allowed_To_Ally(b))) return RA2_EXT_ERR_INVALID_ARGUMENT;
        if (!allied && Session.Type != GAME_NORMAL && (a->Class->IsMultiplayPassive || b->Class->IsMultiplayPassive)) {
            return RA2_EXT_ERR_INVALID_ARGUMENT;
        }
    }
    return RA2_EXT_OK;
}

RA2ExtResult RA2ExtHost::Write_Alliance(RA2ExtHandle from, RA2ExtHandle to, bool allied)
{
    int source, target;
    const auto status = House_IDs(from, to, source, target);
    if (status != RA2_EXT_OK) return status;
    if (this == &Game()) {
        if (Is_Ally(source, target) == allied) return RA2_EXT_OK;
        auto * a = static_cast<HouseClass *>(entities_.at(static_cast<uint32_t>(from)).object);
        auto * b = static_cast<HouseClass *>(entities_.at(static_cast<uint32_t>(to)).object);
        // The engine calls Set_Ally to update the row without re-entering the commit path.
        if (allied) a->Make_Ally(b, false);
        else a->Make_Enemy(b, false);
        if (Is_Ally(source, target) != allied) return RA2_EXT_ERR_INVALID_ARGUMENT;
    } else {
        Set_Ally(source, target, allied);
    }
    return RA2_EXT_OK;
}

void RA2ExtHost::Game_Destroy(const AbstractClass & entity, int frame)
{
    if (active_event_mask_) Destroy_Subscribers(entity, frame);
}

void RA2ExtHost::Destroy_Subscribers(const AbstractClass & entity, int frame)
{
    if (!(active_event_mask_ & (damage_event | destroy_event))) {
        Invalidate_Entity(entity);
        return;
    }
    auto previous = retired_ids_.find(&entity);
    if (previous != retired_ids_.end() && previous->second == entity.ID) return;
    auto found = keys_.find(&entity);
    if (found != keys_.end() && entities_.at(found->second).engine_id != entity.ID) {
        Invalidate_Entity(entity);
        found = keys_.end();
    }
    RA2ExtHandle handle;
    if (found == keys_.end()) {
        const auto kind = Entity_Kind(entity);
        if (!(active_event_mask_ & destroy_event) || kind == RA2_EXT_INVALID) return;
        handle = Bind_Available(kind, const_cast<AbstractClass &>(entity), -1);
        if (!handle) return;
    } else {
        handle = entities_.at(found->second).handle;
    }
    pending_removals_.erase(handle);
    const auto binding = entities_.at(static_cast<uint32_t>(handle));
    const auto kind = Handle_Kind(handle);
    retired_ids_[&entity] = entity.ID;
    terminal_handle_ = handle;
    const auto tick = static_cast<uint64_t>(frame);
    if ((active_event_mask_ & damage_event) && Techno_Kind(kind)) {
        const int64_t lost = int64_t(binding.strength) - static_cast<const ObjectClass &>(entity).Strength;
        if (lost > 0) Dispatch({RA2_EXT_ON_DAMAGE, 0, tick, handle, 0, lost});
    }
    if (active_event_mask_ & destroy_event) Dispatch({RA2_EXT_ON_DESTROY, 0, tick, handle, 0, 0});
    terminal_handle_ = 0;
    Invalidate_Entity(entity);
}

RA2ExtHandle RA2ExtHost::Observe_Actor(AbstractClass & actor, RA2ExtEntityKind kind)
{
    auto retired = retired_ids_.find(&actor);
    if (retired != retired_ids_.end() && retired->second == actor.ID) return 0;
    auto known = keys_.find(&actor);
    if (known != keys_.end()) {
        auto & binding = entities_.at(known->second);
        if (binding.engine_id == actor.ID && Handle_Kind(binding.handle) == kind) {
            if (binding.collection_index < 0) binding.collection_index = unknown_collection_index;
            return binding.handle;
        }
    }
    return Bind_Available(kind, actor, unknown_collection_index);
}

void RA2ExtHost::Observe_Before_Damage(TechnoClass & actor)
{
    if (!(active_event_mask_ & damage_event) || actor.Strength <= 0) return;
    if (auto handle = Observe_Actor(actor, Entity_Kind(actor))) {
        auto & binding = entities_.at(static_cast<uint32_t>(handle));
        if (!binding.observed) {
            binding.strength = actor.Strength;
            binding.observed = true;
        }
    }
}

void RA2ExtHost::Game_Detach(AbstractClass const & entity, int frame)
{
    if (!(active_event_mask_ & (destroy_event | damage_event))) return;
    const auto kind = Entity_Kind(entity);
    if (!Object_Kind(kind)) return;
    const auto & object = static_cast<ObjectClass const &>(entity);
    if (Techno_Kind(kind) && object.Strength <= 0) {
        // Building damage can restore one hit point for a delayed explosion.
        if (kind != RA2_EXT_BUILDING) Game_Destroy(entity, frame);
        return;
    }
    if (!(active_event_mask_ & destroy_event)) return;
    auto & current = const_cast<AbstractClass &>(entity);
    const auto handle = Observe_Actor(current, kind);
    if (!handle) return;
    const auto & binding = entities_.at(static_cast<uint32_t>(handle));
    auto & pending = pending_removals_[handle];
    pending.address = &entity;
    pending.engine_id = entity.ID;
    pending.frame = frame;
    pending.damage = Techno_Kind(kind) ? int64_t(binding.strength) - object.Strength : 0;
    for (RA2ExtProperty prop = 0; prop < pending.properties.size(); ++prop) {
        if (Read_Entity_Property(&current, kind, prop, pending.properties[prop]) == RA2_EXT_OK) {
            pending.readable |= 1u << prop;
        }
    }
}

void RA2ExtHost::Reconcile_Removals()
{
    uint32_t kinds = 0;
    for (const auto & item : pending_removals_) kinds |= 1u << Handle_Kind(item.first);
    auto retain_live = [&](RA2ExtEntityKind kind, auto const & collection) {
        if (!(kinds & (1u << kind))) return;
        for (int i = 0; i < collection.Count(); ++i) {
            auto * object = collection[i];
            auto known = keys_.find(object);
            if (known == keys_.end()) continue;
            auto & binding = entities_.at(known->second);
            if (Handle_Kind(binding.handle) == kind && binding.engine_id == object->ID &&
                pending_removals_.erase(binding.handle)) {
                binding.collection_index = i;
            }
        }
    };
    retain_live(RA2_EXT_UNIT, Units);
    retain_live(RA2_EXT_INFANTRY, Infantry);
    retain_live(RA2_EXT_BUILDING, Buildings);
    retain_live(RA2_EXT_AIRCRAFT, Aircraft);
    retain_live(RA2_EXT_BULLET, Bullets);

    decltype(pending_removals_) removed;
    removed.swap(pending_removals_);
    for (auto const & [handle, pending] : removed) {
        retired_ids_[pending.address] = pending.engine_id;
        const auto tick = static_cast<uint64_t>(pending.frame);
        terminal_snapshot_ = &pending;
        terminal_handle_ = handle;
        if (pending.damage > 0 && (active_event_mask_ & damage_event)) {
            Dispatch({RA2_EXT_ON_DAMAGE, 0, tick, handle, 0, pending.damage});
        }
        if (active_event_mask_ & destroy_event) Dispatch({RA2_EXT_ON_DESTROY, 0, tick, handle, 0, 0});
        terminal_handle_ = 0;
        terminal_snapshot_ = nullptr;
        auto entry = entities_.find(static_cast<uint32_t>(handle));
        if (entry != entities_.end() && entry->second.handle == handle) {
            Invalidate_Entity(Handle_Kind(handle), static_cast<uint32_t>(handle) & slot_mask);
        }
    }
}

void RA2ExtHost::Game_Tick(int frame)
{
    if (active_event_mask_) Tick_Subscribers(frame);
}

void RA2ExtHost::Tick_Subscribers(int frame)
{
    if (frame < 0 || (scenario_ == Scen && last_frame_ == frame)) return;
    const bool starting = last_frame_ < 0 || scenario_ != Scen || frame < last_frame_;
    if (starting && last_frame_ >= 0) {
        const auto previous_mirrors = mirrors_;
        Reset_Scenario_State();
        if (this == &Game()) {
            for (int i = 0; i < Houses.Count(); ++i) {
                auto * house = Houses[i];
                if (house && Valid_House(house->HeapID) && previous_mirrors[house->HeapID]) {
                    On_House_Init(house->HeapID, *previous_mirrors[house->HeapID]);
                    Bind_Entity(house->HeapID, *house);
                }
            }
        }
    }
    last_frame_ = frame;
    scenario_ = Scen;
    const auto tick = static_cast<uint64_t>(frame);
    if (starting) Dispatch({RA2_EXT_ON_SCENARIO_START, 0, tick, 0, 0, 0});
    if (!pending_removals_.empty()) Reconcile_Removals();
    if (!(active_event_mask_ & damage_event)) {
        Dispatch({RA2_EXT_ON_TICK, 0, tick, 0, 0, 0});
        return;
    }
    std::vector<RA2ExtEvent> events;
    auto scan = [&](RA2ExtEntityKind kind, const auto & collection) {
        const uint32_t base = kind << 24;
        for (int i = 0; i < collection.Count(); ++i) {
            ObjectClass * object = collection[i];
            if (!object) continue;
            auto known = keys_.find(object);
            if (known != keys_.end()) {
                const auto key = known->second;
                auto & entry = entities_.at(key);
                if (entry.engine_id != object->ID || (key >> 24) != kind) {
                    Invalidate_Entity(key >> 24, key & slot_mask);
                    known = keys_.end();
                } else {
                    entry.collection_index = i;
                }
            }
            if (object->Strength <= 0) {
                if (known != keys_.end() && !object->IsInLimbo) {
                    Game_Destroy(*object, frame);
                }
                continue;
            }
            if (!object->IsActive || object->IsInLimbo) continue;
            uint32_t key;
            if (known == keys_.end()) {
                auto handle = Bind_Available(kind, *object, i);
                if (!handle) continue;
                key = static_cast<uint32_t>(handle);
            } else {
                key = known->second;
            }
            auto & entry = entities_.at(key);
            const int64_t lost = static_cast<int64_t>(entry.strength) - object->Strength;
            if (entry.observed && lost > 0) {
                events.push_back({RA2_EXT_ON_DAMAGE, 0, tick, entry.handle, 0, lost});
            }
            entry.strength = object->Strength;
            entry.observed = true;
        }
        for (auto it = entities_.lower_bound(base); it != entities_.end() && (it->first >> 24) == kind;) {
            const auto current = it++;
            const auto & entry = current->second;
            const int index = entry.collection_index;
            if (index >= 0 && (index >= collection.Count() || collection[index] != entry.object)) {
                Invalidate_Entity(kind, current->first & slot_mask);
            }
        }
    };
    scan(RA2_EXT_UNIT, Units);
    scan(RA2_EXT_INFANTRY, Infantry);
    scan(RA2_EXT_BUILDING, Buildings);
    scan(RA2_EXT_AIRCRAFT, Aircraft);
    for (const auto & event : events) Dispatch(event);
    Dispatch({RA2_EXT_ON_TICK, 0, tick, 0, 0, 0});
}

void RA2ExtHost::On_House_Init(int id, unsigned & legacy)
{
    if (!Valid_House(id)) return;
    Detach_House_Mirror(&legacy);
    mirrors_[id] = &legacy;
    rows_[id] = {legacy, 0};
    if (id >= 32 && this == &Game()) game_has_extended_alliances_.store(true, std::memory_order_relaxed);
}

void RA2ExtHost::Detach_House_Mirror(unsigned const * mirror_ptr)
{
    if (!mirror_ptr) return;
    for (int id = 0; id < RA2_EXT_MAX_HOUSES; ++id) {
        if (mirrors_[id] == mirror_ptr) {
            mirrors_[id] = nullptr;
            rows_[id] = {};
            kills_.erase(kills_.lower_bound(id * RA2_EXT_MAX_HOUSES),
                        kills_.lower_bound((id + 1) * RA2_EXT_MAX_HOUSES));
        }
    }
}

bool RA2ExtHost::On_House_Destroy(int id, unsigned & legacy)
{
    if (!Valid_House(id) || mirrors_[id] != &legacy) return false;
    mirrors_[id] = nullptr;
    rows_[id] = {};
    kills_.erase(kills_.lower_bound(id * RA2_EXT_MAX_HOUSES), kills_.lower_bound((id + 1) * RA2_EXT_MAX_HOUSES));
    const uint64_t keep = ~(UINT64_C(1) << (id % 64));
    for (int i = 0; i < RA2_EXT_MAX_HOUSES; ++i) {
        rows_[i][id / 64] &= keep;
        if (id < 32 && mirrors_[i]) *mirrors_[i] &= static_cast<unsigned>(keep);
    }
    if (id >= 24) {
        for (auto it = cell_sensors_.begin(); it != cell_sensors_.end();) {
            std::erase_if(it->second, [id](auto const & counts) { return counts.house == id; });
            if (it->second.empty()) it = cell_sensors_.erase(it);
            else ++it;
        }
    }
    if (id >= 32) {
        for (auto it = cell_owners_.begin(); it != cell_owners_.end();) {
            auto & owners = it->second;
            const auto mask = ~(uint32_t{1} << (id % 32));
            owners.occupied[id / 32 - 1] &= mask;
            owners.cloaked[id / 32 - 1] &= mask;
            if (owners.Empty()) {
                it = cell_owners_.erase(it);
            } else ++it;
        }
    }
    return true;
}

void RA2ExtHost::Reset_Scenario_State()
{
    if (dispatching_) return;
    rng_state_ = Scenario_Rng_Seed();
    active_event_mask_ = 0;
    for (auto & module : modules_) {
        module.state = {};
        active_event_mask_ |= module.event_mask;
    }
    last_frame_ = -1;
    scenario_ = nullptr;
    keys_.clear();
    entities_.clear();
    retired_ids_.clear();
    pending_removals_.clear();
    terminal_snapshot_ = nullptr;
    terminal_handle_ = 0;
    rows_.fill({});
    mirrors_.fill(nullptr);
    if (this == &Game()) game_has_extended_alliances_.store(false, std::memory_order_relaxed);
    kills_.clear();
    cell_sensors_.clear();
    cell_owners_.clear();
}

std::array<uint64_t, 2> RA2ExtHost::Get_Alliance_Row(int id) const
{
    if (id < 0 || id >= RA2_EXT_MAX_HOUSES) return {};
    auto row = rows_[id];
    if (mirrors_[id]) row[0] = (row[0] & UINT64_C(0xffffffff00000000)) | *mirrors_[id];
    return row;
}

void RA2ExtHost::Restore_Alliance_Row(int id, std::array<uint64_t, 2> row)
{
    if (id < 0 || id >= RA2_EXT_MAX_HOUSES) return;
    rows_[id] = row;
    if (mirrors_[id]) *mirrors_[id] = static_cast<unsigned>(row[0]);
    if (((row[0] >> 32) || row[1] || (id >= 32 && row[0])) && this == &Game()) {
        game_has_extended_alliances_.store(true, std::memory_order_relaxed);
    }
}

bool RA2ExtHost::Is_Ally(int from, int to) const
{
    const int count = extended_ ? RA2_EXT_MAX_HOUSES : 32;
    if (from < 0 || to < 0 || from >= count || to >= count) return false;
    if (from == to && mirrors_[from]) return true;
    return (Get_Alliance_Row(from)[to / 64] & (UINT64_C(1) << (to % 64))) != 0;
}

void RA2ExtHost::Set_Ally(int from, int to, bool allied)
{
    const int count = extended_ ? RA2_EXT_MAX_HOUSES : 32;
    if (from < 0 || to < 0 || from >= count || to >= count) return;
    auto row = Get_Alliance_Row(from);
    const uint64_t mask = UINT64_C(1) << (to % 64);
    if (allied) row[to / 64] |= mask;
    else row[to / 64] &= ~mask;
    Restore_Alliance_Row(from, row);
}

void RA2ExtHost::Record_Kill(HouseClass & killer, int victim, bool building)
{
    if (!Valid_House(killer.HeapID) || !Valid_House(victim)) return;
    auto & count = victim < 20 ? (building ? killer.BuildingsKilled : killer.UnitsKilled)[victim]
                              : kills_[killer.HeapID * RA2_EXT_MAX_HOUSES + victim][building];
    if (count < INT_MAX) ++count;
}

int RA2ExtHost::Kill_Count(HouseClass const & killer, int victim, bool building) const
{
    if (!Valid_House(killer.HeapID) || !Valid_House(victim)) return 0;
    if (victim < 20) return (building ? killer.BuildingsKilled : killer.UnitsKilled)[victim];
    auto it = kills_.find(killer.HeapID * RA2_EXT_MAX_HOUSES + victim);
    return it == kills_.end() ? 0 : it->second[building];
}

bool RA2ExtHost::Cell_Bit(CellClass const & cell, int house, bool cloak) const
{
    if (!Valid_House(house)) return false;
    const auto bit = uint32_t{1} << (house % 32);
    if (house < 32) return ((cloak ? cell.CloakedBy : cell.OccupiedBy) & bit) != 0;
    if (&cell == &InvalidCell) return false;
    auto it = cell_owners_.find(Cell_Key(cell));
    if (it == cell_owners_.end()) return false;
    return ((cloak ? it->second.cloaked : it->second.occupied)[house / 32 - 1] & bit) != 0;
}

void RA2ExtHost::Set_Cell_Bit(CellClass & cell, int house, bool cloak, bool value)
{
    if (!Valid_House(house)) return;
    const auto bit = uint32_t{1} << (house % 32);
    if (house < 32) {
        auto & word = cloak ? cell.CloakedBy : cell.OccupiedBy;
        if (value) word |= bit;
        else word &= ~bit;
        return;
    }
    if (&cell == &InvalidCell) return;
    const auto key = Cell_Key(cell);
    auto it = value ? cell_owners_.try_emplace(key).first : cell_owners_.find(key);
    if (it == cell_owners_.end()) return;
    auto & owners = it->second;
    auto & word = (cloak ? owners.cloaked : owners.occupied)[house / 32 - 1];
    if (value) word |= bit;
    else {
        word &= ~bit;
        if (owners.Empty()) cell_owners_.erase(it);
    }
}

bool RA2ExtHost::Cell_Occupied(CellClass const & cell, int house) const { return Cell_Bit(cell, house, false); }
bool RA2ExtHost::Cell_Cloaked(CellClass const & cell, int house) const { return Cell_Bit(cell, house, true); }
void RA2ExtHost::Set_Cell_Occupied(CellClass & cell, int house, bool value) { Set_Cell_Bit(cell, house, false, value); }
void RA2ExtHost::Set_Cell_Cloaked(CellClass & cell, int house, bool value) { Set_Cell_Bit(cell, house, true, value); }

bool RA2ExtHost::Cell_Sensed(CellClass const & cell, int house, bool disguise) const
{
    if (!Valid_House(house)) return false;
    if (house < 24) return (disguise ? cell.DisguiseSensorsOfHouses : cell.SensorsOfHouses)[house] != 0;
    if (&cell == &InvalidCell) return false;
    auto it = cell_sensors_.find(Cell_Key(cell));
    if (it != cell_sensors_.end()) {
        for (auto const & counts : it->second) if (counts.house == house) return counts.count[disguise] != 0;
    }
    return false;
}

void RA2ExtHost::Set_Cell_Sensed(CellClass & cell, int house, bool disguise, bool add)
{
    if (!Valid_House(house)) return;
    auto adjust = [add](uint16_t & count) {
        if (add && count < UINT16_MAX) ++count;
        if (!add && count) --count;
    };
    if (house < 24) {
        adjust((disguise ? cell.DisguiseSensorsOfHouses : cell.SensorsOfHouses)[house]);
        return;
    }
    if (&cell == &InvalidCell) return;
    const auto key = Cell_Key(cell);
    auto it = add ? cell_sensors_.try_emplace(key).first : cell_sensors_.find(key);
    if (it == cell_sensors_.end()) return;
    auto & sensors = it->second;
    auto owner = std::find_if(sensors.begin(), sensors.end(), [house](auto const & c) { return c.house == house; });
    if (owner == sensors.end()) {
        if (add) sensors.emplace_back(SensorCounts{static_cast<uint8_t>(house)}).count[disguise] = 1;
    } else {
        adjust(owner->count[disguise]);
        if (!owner->count[0] && !owner->count[1]) sensors.erase(owner);
        if (sensors.empty()) cell_sensors_.erase(it);
    }
}

void RA2ExtHost::Clear_Cell(CellClass const & cell)
{
    const auto key = Cell_Key(cell);
    cell_sensors_.erase(key);
    cell_owners_.erase(key);
}

static_assert(sizeof(RA2ExtInstruction) == 16 && sizeof(RA2ExtEvent) == 40);
static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<double>::is_iec559);

extern "C" float RA2_EXT_CALL RA2Ext_Canonicalize_F32(float value)
{
    const auto bits = std::bit_cast<uint32_t>(value);
    return (bits & UINT32_C(0x7FFFFFFF)) > UINT32_C(0x7F800000)
        ? std::bit_cast<float>(UINT32_C(0x7FC00000)) : value;
}

extern "C" double RA2_EXT_CALL RA2Ext_Canonicalize_F64(double value)
{
    const auto bits = std::bit_cast<uint64_t>(value);
    return (bits & UINT64_C(0x7FFFFFFFFFFFFFFF)) > UINT64_C(0x7FF0000000000000)
        ? std::bit_cast<double>(UINT64_C(0x7FF8000000000000)) : value;
}

struct RA2ExtInvocation;

namespace {

bool Valid_Subscription(RA2ExtAuthority authority, uint32_t mask)
{
    constexpr uint32_t known_events = (RA2_EXT_EVENT_MASK(RA2_EXT_ON_DESTROY) << 1) - 1;
    return (authority == RA2_EXT_SIM || authority == RA2_EXT_CLIENT_READ_ONLY)
        && mask != 0 && (mask & ~known_events) == 0;
}

struct PendingWrite {
    int64_t value;
    int64_t original;
};

// The active invocation and its event data live on the simulation thread's stack.
thread_local RA2ExtInvocation * ActiveInvocation = nullptr;

} // namespace

struct RA2ExtInvocation {
    using WriteKey = std::tuple<uint32_t, RA2ExtHandle, uint64_t>;
    RA2ExtHost & host;
    RA2ExtAuthority authority;
    uint32_t fuel;
    uint32_t rng;
    RA2ExtResult fault = RA2_EXT_OK;
    RA2ExtResult native_error = RA2_EXT_OK;
    uint64_t context = 0;
    std::map<WriteKey, PendingWrite> writes;

    bool Charge(uint32_t units = 1)
    {
        if (fault != RA2_EXT_OK) return false;
        if (fuel < units) {
            fuel = 0;
            fault = RA2_EXT_ERR_OUT_OF_FUEL;
            return false;
        }
        fuel -= units;
        return true;
    }

    RA2ExtResult Read(const WriteKey & key, int64_t & value) const
    {
        const auto [service, handle, selector] = key;
        if (service == RA2_EXT_SET_PROP) {
            return host.Read_Property(handle, static_cast<RA2ExtProperty>(selector), value);
        }
        bool allied = false;
        const auto status = host.Read_Alliance(handle, selector, allied);
        value = allied;
        return status;
    }

    RA2ExtResult Write(const WriteKey & key, int64_t value)
    {
        const auto [service, handle, selector] = key;
        if (service == RA2_EXT_SET_PROP) {
            return host.Write_Property(handle, static_cast<RA2ExtProperty>(selector), value);
        }
        return host.Write_Alliance(handle, selector, value != 0);
    }

    RA2ExtResult Validate(const WriteKey & key, int64_t value) const
    {
        const auto [service, handle, selector] = key;
        if (service == RA2_EXT_SET_PROP) {
            return host.Validate_Property_Write(handle, static_cast<RA2ExtProperty>(selector), value);
        }
        if (value != 0 && value != 1) return RA2_EXT_ERR_INVALID_ARGUMENT;
        return host.Validate_Alliance_Write(handle, selector, value != 0);
    }

    RA2ExtResult Call(int64_t service, uint64_t first, uint64_t second, uint64_t third, uint64_t & result)
    {
        if (!Charge()) return fault;
        const bool mutating = service == RA2_EXT_SET_PROP || service == RA2_EXT_SET_ALLY
            || service == RA2_EXT_RANDOM_RANGED;
        if (mutating && authority != RA2_EXT_SIM) return RA2_EXT_ERR_PERMISSION_DENIED;
        if (service == RA2_EXT_RANDOM_RANGED) {
            const auto low = std::bit_cast<int64_t>(first);
            const auto high = std::bit_cast<int64_t>(second);
            if (low < INT32_MIN || high > INT32_MAX || low > high) return RA2_EXT_ERR_INVALID_ARGUMENT;
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            const auto width = static_cast<uint64_t>(high - low) + 1;
            result = static_cast<uint64_t>(low + static_cast<int64_t>((rng * width) >> 32));
            return RA2_EXT_OK;
        }
        const bool property = service == RA2_EXT_GET_PROP || service == RA2_EXT_SET_PROP;
        if (!property && service != RA2_EXT_IS_ALLY && service != RA2_EXT_SET_ALLY) {
            return RA2_EXT_ERR_INVALID_INSTRUCTION;
        }
        if (property && second > UINT32_MAX) return RA2_EXT_ERR_INVALID_PROPERTY;
        WriteKey key{property ? RA2_EXT_SET_PROP : RA2_EXT_SET_ALLY, first, second};
        if (mutating) {
            const auto value = std::bit_cast<int64_t>(third);
            const auto status = Validate(key, value);
            if (status != RA2_EXT_OK) return status;
            writes[key].value = value;
            result = 0;
        } else {
            int64_t actual = 0;
            const auto status = Read(key, actual);
            if (status != RA2_EXT_OK) return status;
            const auto it = writes.find(key);
            result = static_cast<uint64_t>(it == writes.end() ? actual : it->second.value);
        }
        return RA2_EXT_OK;
    }

    RA2ExtResult Validate_Commit()
    {
        // Validate later diplomacy decisions against earlier changes before running engine side effects.
        struct Preview {
            RA2ExtHost & host;
            std::map<int, RA2ExtHost::AllianceRow> originals;
            void Set(int id, int other, bool allied)
            {
                originals.try_emplace(id, host.Get_Alliance_Row(id));
                host.Set_Ally(id, other, allied);
            }
            ~Preview()
            {
                for (auto const & [id, row] : originals) host.Restore_Alliance_Row(id, row);
            }
        } preview{host};
        for (auto & [key, change] : writes) {
            auto status = Validate(key, change.value);
            if (status == RA2_EXT_OK) status = Read(key, change.original);
            if (status != RA2_EXT_OK) return status;
            auto const & [service, from, to] = key;
            if (service == RA2_EXT_SET_ALLY && &host == &RA2ExtHost::Game() && change.value != change.original) {
                int source, target;
                host.House_IDs(from, to, source, target);
                preview.Set(source, target, change.value != 0);
                if (!change.value && host.Is_Ally(target, source)) preview.Set(target, source, false);
            }
        }
        return RA2_EXT_OK;
    }

    RA2ExtResult Commit()
    {
        if (!writes.empty()) {
            const auto status = Validate_Commit();
            if (status != RA2_EXT_OK) return status;
        }
        for (auto it = writes.begin(); it != writes.end(); ++it) {
            const auto status = Write(it->first, it->second.value);
            if (status != RA2_EXT_OK) {
                while (it != writes.begin()) {
                    --it;
                    Write(it->first, it->second.original);
                }
                return status;
            }
        }
        host.rng_state_ = rng;
        return RA2_EXT_OK;
    }

    // Integer arithmetic wraps modulo 2^64, including INT64_MIN divided by -1.
    RA2ExtResult Execute(std::span<const RA2ExtInstruction> code, const RA2ExtEvent & event)
    {
        std::array<uint64_t, RA2_EXT_REGISTERS> regs{event.subject, event.other,
            static_cast<uint64_t>(event.value), event.tick};
        int64_t pc = 0;
        const auto length = static_cast<int64_t>(code.size());
        while (pc < length) {
            if (!Charge()) return fault;
            const auto & ins = code[static_cast<size_t>(pc++)];
            if (ins.reserved != 0) return RA2_EXT_ERR_INVALID_INSTRUCTION;
            if (ins.op == RA2_EXT_RET) return RA2_EXT_OK;
            if (ins.op != RA2_EXT_JMP && ins.a >= regs.size()) return RA2_EXT_ERR_INVALID_INSTRUCTION;
            if (ins.op == RA2_EXT_JMP || ins.op == RA2_EXT_JZ) {
                if (ins.op == RA2_EXT_JMP || regs[ins.a] == 0) {
                    if (ins.imm < -pc || ins.imm >= length - pc) return RA2_EXT_ERR_BAD_JUMP;
                    pc += ins.imm;
                }
                continue;
            }
            if (ins.op == RA2_EXT_LOAD_IMM) {
                regs[ins.a] = static_cast<uint64_t>(ins.imm);
                continue;
            }
            if (ins.op == RA2_EXT_CALL_HOST) {
                const int arity = ins.imm == RA2_EXT_SET_PROP || ins.imm == RA2_EXT_SET_ALLY ? 3 : 2;
                if (ins.b + arity > RA2_EXT_REGISTERS) return RA2_EXT_ERR_INVALID_INSTRUCTION;
                auto status = Call(ins.imm, regs[ins.b], regs[ins.b + 1],
                    arity == 3 ? regs[ins.b + 2] : 0, regs[ins.a]);
                if (status != RA2_EXT_OK) return status;
                continue;
            }
            if (ins.b >= regs.size() || ins.c >= regs.size()) return RA2_EXT_ERR_INVALID_INSTRUCTION;
            const uint64_t b = regs[ins.b], c = regs[ins.c];
            const int64_t sb = std::bit_cast<int64_t>(b), sc = std::bit_cast<int64_t>(c);
            switch (ins.op) {
                case RA2_EXT_ADD: regs[ins.a] = b + c; break;
                case RA2_EXT_SUB: regs[ins.a] = b - c; break;
                case RA2_EXT_MUL: regs[ins.a] = b * c; break;
                case RA2_EXT_DIV_SAFE:
                    if (sc == 0) return RA2_EXT_ERR_DIVIDE_BY_ZERO;
                    regs[ins.a] = sb == INT64_MIN && sc == -1 ? b : static_cast<uint64_t>(sb / sc);
                    break;
                case RA2_EXT_CMP_LT: regs[ins.a] = sb < sc; break;
                case RA2_EXT_CMP_EQ: regs[ins.a] = b == c; break;
                default: return RA2_EXT_ERR_INVALID_INSTRUCTION;
            }
        }
        return RA2_EXT_ERR_BAD_JUMP;
    }

    static RA2ExtResult Check_Context(RA2ExtContext token)
    {
        auto * tx = ActiveInvocation;
        if (!tx) return RA2_EXT_ERR_PERMISSION_DENIED;
        if (token == tx->context) return RA2_EXT_OK;
        if (!tx->Charge()) return tx->fault;
        if (tx->native_error == RA2_EXT_OK) tx->native_error = RA2_EXT_ERR_PERMISSION_DENIED;
        return RA2_EXT_ERR_PERMISSION_DENIED;
    }

    template<typename T>
    static RA2ExtResult Native_Call(RA2ExtContext token, int64_t service, uint64_t a, uint64_t b, uint64_t c, T * out)
    {
        const auto access = Check_Context(token);
        if (access != RA2_EXT_OK) return access;
        auto * tx = ActiveInvocation;
        uint64_t value = 0;
        auto result = tx->Call(service, a, b, c, value);
        if (result == RA2_EXT_OK) {
            if (out) *out = static_cast<T>(value);
            else result = RA2_EXT_ERR_INVALID_ARGUMENT;
        }
        if (tx->native_error == RA2_EXT_OK) tx->native_error = result;
        return result;
    }

    static RA2ExtResult RA2_EXT_CALL Get_Prop(RA2ExtContext context, RA2ExtHandle entity, RA2ExtProperty prop, int64_t * out)
    {
        return Native_Call(context, RA2_EXT_GET_PROP, entity, prop, 0, out);
    }

    static RA2ExtResult RA2_EXT_CALL Set_Prop(RA2ExtContext context, RA2ExtHandle entity, RA2ExtProperty prop, int64_t value)
    {
        uint64_t ignored;
        return Native_Call(context, RA2_EXT_SET_PROP, entity, prop, static_cast<uint64_t>(value), &ignored);
    }

    static RA2ExtResult RA2_EXT_CALL Is_Ally(RA2ExtContext context, RA2ExtHandle house, RA2ExtHandle other, uint32_t * out)
    {
        return Native_Call(context, RA2_EXT_IS_ALLY, house, other, 0, out);
    }

    static RA2ExtResult RA2_EXT_CALL Set_Ally(RA2ExtContext context, RA2ExtHandle house, RA2ExtHandle other, uint32_t allied)
    {
        uint64_t ignored;
        return Native_Call(context, RA2_EXT_SET_ALLY, house, other, allied, &ignored);
    }

    static RA2ExtResult RA2_EXT_CALL Random_Ranged(RA2ExtContext context, int32_t low, int32_t high, int32_t * out)
    {
        return Native_Call(context, RA2_EXT_RANDOM_RANGED, static_cast<uint64_t>(low), static_cast<uint64_t>(high), 0, out);
    }

    static RA2ExtResult RA2_EXT_CALL Consume_Fuel(RA2ExtContext context, uint32_t units)
    {
        const auto access = Check_Context(context);
        if (access != RA2_EXT_OK) return access;
        auto * tx = ActiveInvocation;
        if (tx->Charge()) tx->Charge(units);
        return tx->fault;
    }

    RA2ExtResult Invoke(RA2ExtCallback callback, RA2ExtEvent event)
    {
        static const RA2ExtAPI api{RA2_EXT_ABI_VERSION, sizeof(RA2ExtAPI), Get_Prop, Set_Prop,
            Is_Ally, Set_Ally, Random_Ranged, Consume_Fuel};
        if (!Charge()) return fault;
        const bool client = authority == RA2_EXT_CLIENT_READ_ONLY;
        auto & serial = client ? host.client_invocation_serial_ : host.invocation_serial_;
        constexpr uint64_t client_bit = UINT64_C(1) << 63;
        if (serial == client_bit - 1) return RA2_EXT_ERR_CALLBACK;
        context = ++serial | (client ? client_bit : 0);
        struct Restore {
            RA2ExtInvocation * previous;
            ~Restore() { ActiveInvocation = previous; }
        } restore{ActiveInvocation};
        ActiveInvocation = this;
        const auto result = callback(&api, context, &event);
        if (fault != RA2_EXT_OK) return fault;
        return native_error == RA2_EXT_OK ? result : native_error;
    }
};

uint32_t RA2ExtHost::Register_Bytecode(RA2ExtAuthority authority, uint32_t event_mask,
    std::span<const RA2ExtInstruction> code)
{
    if (dispatching_ || !Valid_Subscription(authority, event_mask) || code.empty()
        || code.size() > UINT32_MAX || modules_.size() >= UINT32_MAX) return 0;
    modules_.push_back({authority, event_mask, {code.begin(), code.end()}, nullptr, {}});
    active_event_mask_ |= event_mask;
    return static_cast<uint32_t>(modules_.size());
}

uint32_t RA2ExtHost::Register_Module(const RA2ExtModuleDesc & desc)
{
    if (dispatching_ || desc.abi_version != RA2_EXT_ABI_VERSION || desc.struct_size < sizeof(desc)
        || !desc.callback || !Valid_Subscription(desc.authority, desc.event_mask)
        || modules_.size() >= UINT32_MAX) return 0;
    modules_.push_back({desc.authority, desc.event_mask, {}, desc.callback, {}});
    active_event_mask_ |= desc.event_mask;
    return static_cast<uint32_t>(modules_.size());
}

void RA2ExtHost::Set_Fuel_Budget(uint32_t budget)
{
    if (!dispatching_) fuel_budget_ = budget;
}

RA2ExtModuleState RA2ExtHost::Module_State(uint32_t module) const
{
    if (module == 0 || module > modules_.size()) return {RA2_EXT_ERR_INVALID_ARGUMENT, 0, 0, true};
    return modules_[module - 1].state;
}

void RA2ExtHost::Dispatch(const RA2ExtEvent & event)
{
    if (dispatching_ || event.kind > RA2_EXT_ON_DESTROY || event.reserved != 0 ||
        !(active_event_mask_ & RA2_EXT_EVENT_MASK(event.kind))) return;
    dispatching_ = true;
    bool faulted = false;
    for (auto & module : modules_) {
        if (module.state.disabled || !(module.event_mask & RA2_EXT_EVENT_MASK(event.kind))) continue;
        RA2ExtInvocation invocation{*this, module.authority, fuel_budget_, rng_state_};
        RA2ExtResult result;
        try {
            result = module.callback ? invocation.Invoke(module.callback, event) : invocation.Execute(module.code, event);
            if (result == RA2_EXT_OK) result = invocation.Commit();
        } catch (...) {
            result = RA2_EXT_ERR_CALLBACK;
        }
        module.state = {result, invocation.fuel, result == RA2_EXT_OK ? 0 : event.tick, result != RA2_EXT_OK};
        faulted |= module.state.disabled;
    }
    if (faulted) {
        active_event_mask_ = 0;
        for (auto const & module : modules_) if (!module.state.disabled) active_event_mask_ |= module.event_mask;
    }
    dispatching_ = false;
}

#endif
