// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#ifdef RA2_MODERN_BUILD

#include "ra2_ext_abi.h"
#include <array>
#include <atomic>
#include <map>
#include <span>
#include <unordered_map>
#include <vector>

class AbstractClass;
class CellClass;
class HouseClass;
class INIClass;
class ScenarioClass;
class TechnoClass;

struct RA2ExtModuleState {
    RA2ExtResult result{};
    uint32_t fuel_remaining{};
    uint64_t fault_tick{};
    bool disabled{};
};

// Engine bindings and event delivery run on the simulation thread.
class RA2ExtHost {
public:
    RA2ExtHost();
    RA2ExtHost(const RA2ExtHost &) = delete;
    RA2ExtHost & operator=(const RA2ExtHost &) = delete;
    static RA2ExtHost & Game();
    static bool Has_Extended_Alliances() { return game_has_extended_alliances_.load(std::memory_order_relaxed); }
    static void Configure_From_INI(INIClass const & ini);
    static bool Is_Extended_Houses_Enabled() { return Game().Extended_Houses_Enabled(); }
    bool Extended_Houses_Enabled() const { return extended_; }
    void Set_Extended_Houses(bool enabled) { extended_ = enabled; }
    void Set_Fuel_Budget(uint32_t fuel);

    using AllianceRow = std::array<uint64_t, 2>;
    void On_House_Init(int id, unsigned & legacy);
    void Detach_House_Mirror(unsigned const * mirror_ptr);
    bool On_House_Destroy(int id, unsigned & legacy);
    bool Is_Ally(int from, int to) const;
    void Set_Ally(int from, int to, bool allied);
    AllianceRow Get_Alliance_Row(int id) const;
    void Restore_Alliance_Row(int id, AllianceRow row);
    void Record_Kill(HouseClass & killer, int victim, bool building);
    int Kill_Count(HouseClass const & killer, int victim, bool building) const;
    bool Cell_Occupied(CellClass const & cell, int house) const;
    void Set_Cell_Occupied(CellClass & cell, int house, bool value);
    bool Cell_Cloaked(CellClass const & cell, int house) const;
    void Set_Cell_Cloaked(CellClass & cell, int house, bool value);
    bool Cell_Sensed(CellClass const & cell, int house, bool disguise) const;
    void Set_Cell_Sensed(CellClass & cell, int house, bool disguise, bool add);
    void Clear_Cell(CellClass const & cell);
    void Reset_Scenario_State();

    // Owners of bindings outside engine collections invalidate them before releasing storage.
    RA2ExtHandle Bind_Entity(uint32_t slot, AbstractClass & entity);
    void Invalidate_Entity(RA2ExtEntityKind kind, uint32_t slot);
    void Invalidate_Entity(AbstractClass const & entity);
    RA2ExtResult Resolve_Handle(RA2ExtHandle handle, AbstractClass *& entity) const;
    RA2ExtResult Read_Property(RA2ExtHandle handle, RA2ExtProperty prop, int64_t & value) const;
    RA2ExtResult Read_Alliance(RA2ExtHandle from, RA2ExtHandle to, bool & allied) const;

    uint32_t Register_Bytecode(RA2ExtAuthority authority, uint32_t event_mask,
        std::span<const RA2ExtInstruction> code);
    uint32_t Register_Module(const RA2ExtModuleDesc & descriptor);
    RA2ExtModuleState Module_State(uint32_t id) const;
    void Dispatch(const RA2ExtEvent & event);
    void Game_Tick(int frame);
    void Game_Destroy(AbstractClass const & entity, int frame);
    void Game_Detach(AbstractClass const & entity, int frame);
    void Observe_Before_Damage(TechnoClass & actor);

private:
    friend struct RA2ExtInvocation;
    struct Entity {
        AbstractClass * object;
        RA2ExtHandle handle;
        int engine_id;
        int strength;
        int collection_index;
        bool observed;
    };
    struct Module {
        RA2ExtAuthority authority;
        uint32_t event_mask;
        std::vector<RA2ExtInstruction> code;
        RA2ExtCallback callback;
        RA2ExtModuleState state;
    };
    struct CellOwners {
        std::array<uint32_t, 3> occupied{}, cloaked{};
        bool Empty() const { return occupied == decltype(occupied){} && cloaked == decltype(cloaked){}; }
    };
    struct SensorCounts {
        uint8_t house;
        std::array<uint16_t, 2> count{};
    };
    std::unordered_map<uint32_t, CellOwners> cell_owners_;
    std::unordered_map<uint32_t, std::vector<SensorCounts>> cell_sensors_;
    std::map<int, std::array<int, 2>> kills_;
    bool Cell_Bit(CellClass const & cell, int house, bool cloak) const;
    void Set_Cell_Bit(CellClass & cell, int house, bool cloak, bool value);
    void Tick_Subscribers(int frame);
    void Destroy_Subscribers(AbstractClass const & entity, int frame);

    RA2ExtHandle Bind(uint32_t key, AbstractClass & entity, int collection_index);
    RA2ExtHandle Bind_Available(RA2ExtEntityKind kind, AbstractClass & entity, int collection_index);
    RA2ExtHandle Handle_Of(AbstractClass const * entity) const;
    RA2ExtResult Validate_Property_Write(RA2ExtHandle handle, RA2ExtProperty prop, int64_t value) const;
    RA2ExtResult Write_Property(RA2ExtHandle handle, RA2ExtProperty prop, int64_t value);
    RA2ExtResult House_IDs(RA2ExtHandle from, RA2ExtHandle to, int & source, int & target) const;
    RA2ExtResult Validate_Alliance_Write(RA2ExtHandle from, RA2ExtHandle to, bool allied) const;
    RA2ExtResult Write_Alliance(RA2ExtHandle from, RA2ExtHandle to, bool allied);

    std::array<AllianceRow, RA2_EXT_MAX_HOUSES> rows_{};
    static std::atomic<bool> game_has_extended_alliances_;
    std::array<unsigned *, RA2_EXT_MAX_HOUSES> mirrors_{};
    bool extended_ = true;
    std::map<uint32_t, Entity> entities_;
    std::unordered_map<const AbstractClass *, uint32_t> keys_;
    uint32_t last_serial_ = 0;
    std::vector<Module> modules_;
    uint32_t active_event_mask_ = 0;
    struct PendingRemoval {
        AbstractClass const * address;
        int engine_id;
        int frame;
        int64_t damage;
        uint32_t readable;
        std::array<int64_t, RA2_EXT_PROP_OWNER_HANDLE + 1> properties;
    };
    std::map<RA2ExtHandle, PendingRemoval> pending_removals_;
    PendingRemoval const * terminal_snapshot_ = nullptr;
    void Reconcile_Removals();
    RA2ExtHandle Observe_Actor(AbstractClass & actor, RA2ExtEntityKind kind);
    RA2ExtResult Read_Entity_Property(AbstractClass * entity, RA2ExtEntityKind kind,
        RA2ExtProperty prop, int64_t & value) const;
    RA2ExtHandle terminal_handle_ = 0;
    std::unordered_map<AbstractClass const *, int> retired_ids_;
    uint32_t fuel_budget_ = 100000;
    uint32_t rng_state_;
    uint64_t invocation_serial_ = 0, client_invocation_serial_ = 0;
    bool dispatching_ = false;
    ScenarioClass const * scenario_ = nullptr;
    int last_frame_ = -1;
};

#endif
