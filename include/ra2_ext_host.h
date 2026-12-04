// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#ifdef RA2_MODERN_BUILD

#include "ra2_ext_abi.h"
#include <array>
#include <map>
#include <span>
#include <unordered_map>
#include <vector>

class AbstractClass;
class INIClass;
class ScenarioClass;

struct RA2ExtModuleState {
    RA2ExtResult result{};
    uint32_t fuel_remaining{};
    uint64_t fault_tick{};
    bool disabled{};
};

// Engine bindings and event delivery run on the simulation thread.
class RA2ExtHost {
public:
    RA2ExtHost() = default;
    RA2ExtHost(const RA2ExtHost &) = delete;
    RA2ExtHost & operator=(const RA2ExtHost &) = delete;
    static RA2ExtHost & Game();
    static void Configure_From_INI(INIClass const & ini);
    static bool Is_Extended_Houses_Enabled() { return Game().Extended_Houses_Enabled(); }
    bool Extended_Houses_Enabled() const { return extended_; }
    void Set_Extended_Houses(bool enabled) { extended_ = enabled; }
    void Set_Fuel_Budget(uint32_t fuel);

    using AllianceRow = std::array<uint64_t, 2>;
    void On_House_Init(int id, unsigned & legacy);
    void On_House_Destroy(int id, unsigned & legacy);
    bool Is_Ally(int from, int to) const;
    void Set_Ally(int from, int to, bool allied);
    AllianceRow Get_Alliance_Row(int id) const;
    void Restore_Alliance_Row(int id, AllianceRow row);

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

    RA2ExtHandle Bind(uint32_t key, AbstractClass & entity, int collection_index);
    RA2ExtHandle Handle_Of(AbstractClass const * entity) const;
    RA2ExtResult Validate_Property_Write(RA2ExtHandle handle, RA2ExtProperty prop, int64_t value) const;
    RA2ExtResult Write_Property(RA2ExtHandle handle, RA2ExtProperty prop, int64_t value);
    RA2ExtResult House_IDs(RA2ExtHandle from, RA2ExtHandle to, int & source, int & target) const;
    RA2ExtResult Validate_Alliance_Write(RA2ExtHandle from, RA2ExtHandle to, bool allied) const;
    RA2ExtResult Write_Alliance(RA2ExtHandle from, RA2ExtHandle to, bool allied);

    mutable std::array<AllianceRow, RA2_EXT_MAX_HOUSES> rows_{};
    std::array<unsigned *, RA2_EXT_MAX_HOUSES> mirrors_{};
    bool extended_ = true;
    std::map<uint32_t, Entity> entities_;
    std::unordered_map<const AbstractClass *, uint32_t> keys_;
    uint32_t last_serial_ = 0;
    std::vector<Module> modules_;
    uint32_t fuel_budget_ = 100000;
    uint32_t rng_state_ = 0x6D2B79F5u;
    uint64_t invocation_serial_ = 0, client_invocation_serial_ = 0;
    bool dispatching_ = false;
    ScenarioClass const * scenario_ = nullptr;
    int last_frame_ = -1;
};

#endif
