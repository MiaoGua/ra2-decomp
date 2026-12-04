// SPDX-License-Identifier: MIT

#include "always.h"
#include "ra2_ext_host.h"
#include "_rules.h"
#include "cell.h"
#include "bullet.h"
#include "building.h"
#include "house.h"
#include "houstype.h"
#include "globals.h"
#include "ini.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "swizzle.h"
#include "unit.h"
#include "unittype.h"

#include <array>
#include <bit>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {

void Require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

void Test_Floats()
{
    for (uint32_t bits : {0x7f800001u, 0x7fc12345u, 0xff800001u, 0xfffabcdeu}) {
        Require(std::bit_cast<uint32_t>(RA2Ext_Canonicalize_F32(std::bit_cast<float>(bits))) == 0x7fc00000u,
                "noncanonical float NaN");
    }
    for (uint64_t bits : {0x7ff0000000000001ull, 0x7ff80000abcdef12ull,
                          0xfff0000000000001ull, 0xfff8000012345678ull}) {
        Require(std::bit_cast<uint64_t>(RA2Ext_Canonicalize_F64(std::bit_cast<double>(bits))) ==
                0x7ff8000000000000ull, "noncanonical double NaN");
    }
    for (uint32_t bits : {0u, 0x80000000u, 1u, 0x3fa00000u, 0x7f800000u, 0xff800000u}) {
        Require(std::bit_cast<uint32_t>(RA2Ext_Canonicalize_F32(std::bit_cast<float>(bits))) == bits,
                "changed non-NaN float");
    }
    for (uint64_t bits : {0ull, 0x8000000000000000ull, 1ull, 0x3ff4000000000000ull,
                          0x7ff0000000000000ull, 0xfff0000000000000ull}) {
        Require(std::bit_cast<uint64_t>(RA2Ext_Canonicalize_F64(std::bit_cast<double>(bits))) == bits,
                "changed non-NaN double");
    }
}

struct World {
    std::vector<std::unique_ptr<unsigned char[]>> storage;
    std::array<std::unique_ptr<HouseClass>, RA2_EXT_MAX_HOUSES> houses;
    HouseTypeClass* country;
    UnitTypeClass* unit_type;

    template<class T> T* Uninitialized_Engine_Object()
    {
        storage.push_back(std::make_unique<unsigned char[]>(sizeof(T)));
        return ::new (storage.back().get()) T(NoInitClass{});
    }

    World()
    {
        Rule = Uninitialized_Engine_Object<RulesClass>();
        Scen = Uninitialized_Engine_Object<ScenarioClass>();
        Scen->RandomNumber = Random2Class(12345);
        Session.Type = GAME_NORMAL;
        ++ScenarioInit;
        country = Uninitialized_Engine_Object<HouseTypeClass>();
        unit_type = Uninitialized_Engine_Object<UnitTypeClass>();
        unit_type->MaxStrength = 200;
        for (auto& house : houses) {
            house = std::make_unique<HouseClass>();
            house->Class = country;
        }
    }

    UnitClass& Add_Unit()
    {
        auto* unit = Uninitialized_Engine_Object<UnitClass>();
        unit->Class = unit_type;
        unit->House = houses[45].get();
        unit->ID = Scen->Get_Unique_ID();
        unit->AbstractFlags = 7;
        unit->IsActive = true;
        unit->IsInLimbo = false;
        unit->IsInPlayfield = true;
        unit->Strength = 80;
        unit->Position = Coord(-32, 72, 5);
        unit->CurrentMission = MISSION_GUARD;
        return *unit;
    }

    ~World()
    {
        Units.Clear();
        Technos.Clear();
        for (auto& house : houses) house.reset();
        Rule = nullptr;
        Scen = nullptr;
        --ScenarioInit;
    }
};

void Test_House_Boundaries(World& world)
{
    auto& game = RA2ExtHost::Game();
    auto& house = *world.houses[42];
    {
        auto extra = std::make_unique<HouseClass>();
        Require(extra->HeapID == HOUSE_NONE && Houses.Count() == RA2_EXT_MAX_HOUSES,
                "129th house acquired a live house ID");
    }
    CellClass cell, neighbor;
    cell.Set_CellID(Cell(5, 8));
    neighbor.Set_CellID(Cell(6, 8));
    const auto low = static_cast<HousesType>(23);
    cell.Unsensed_By(low);
    cell.Disguise_Unsensed_By(low);
    Require(!cell.Is_Sensed(low) && !cell.Is_Disguise_Sensed(low), "empty legacy sensor count wrapped");
    cell.SensorsOfHouses[low] = cell.DisguiseSensorsOfHouses[low] = UINT16_MAX;
    cell.Sensed_By(low);
    cell.Disguise_Sensed_By(low);
    Require(cell.Is_Sensed(low) && cell.Is_Disguise_Sensed(low) &&
            cell.SensorsOfHouses[low] == UINT16_MAX && cell.DisguiseSensorsOfHouses[low] == UINT16_MAX,
            "full legacy sensor count wrapped");
    cell.SensorsOfHouses[low] = cell.DisguiseSensorsOfHouses[low] = 0;
    for (const int id : {19, 20, 23, 24, 31, 32, 127}) {
        const auto slot = static_cast<HousesType>(id);
        game.Record_Kill(house, id, false);
        game.Record_Kill(house, id, false);
        game.Record_Kill(house, id, true);
        Require(game.Kill_Count(house, id, false) == 2 && game.Kill_Count(house, id, true) == 1 &&
                game.Kill_Count(*world.houses[43], id, false) == 0, "kills mixed owners or categories");
        if (id < 20) Require(house.UnitsKilled[id] == 2 && house.BuildingsKilled[id] == 1,
                             "legacy kill arrays did not receive the increments");
        cell.Sensed_By(slot);
        cell.Sensed_By(slot);
        cell.Disguise_Sensed_By(slot);
        cell.Cloaked_By(slot);
        game.Set_Cell_Occupied(cell, id, true);
        Require(game.Cell_Occupied(cell, id) && !game.Cell_Occupied(neighbor, id) &&
                cell.Is_Sensed(slot) && cell.Is_Disguise_Sensed(slot) && cell.Is_Cloaked(slot) &&
                !neighbor.Is_Sensed(slot) && !neighbor.Is_Disguise_Sensed(slot) && !neighbor.Is_Cloaked(slot),
                "cell sensor or cloak owner leaked into another cell");
        if (id < 24) Require(cell.SensorsOfHouses[id] == 2 && cell.DisguiseSensorsOfHouses[id] == 1,
                             "legacy sensor arrays lost reference counts");
        cell.Unsensed_By(slot);
        cell.Disguise_Unsensed_By(slot);
        Require(cell.Is_Sensed(slot) && !cell.Is_Disguise_Sensed(slot), "sensor counters were not independent");
    }
    for (const int id : {19, 20, 23, 24, 31, 32, 127}) {
        const auto slot = static_cast<HousesType>(id);
        cell.Unsensed_By(slot);
        Require(!cell.Is_Sensed(slot) && cell.Is_Cloaked(slot), "sensor removal changed another owner or cloak");
        cell.Uncloaked_By(slot);
        Require(!cell.Is_Cloaked(slot) && game.Cell_Occupied(cell, id), "cloak owner removal changed occupation");
        game.Set_Cell_Occupied(cell, id, false);
        Require(!game.Cell_Occupied(cell, id), "occupation owner survived removal");
    }
    for (const int id : {-1, 128}) {
        const auto slot = static_cast<HousesType>(id);
        game.Record_Kill(house, id, false);
        game.Record_Kill(house, id, true);
        cell.Sensed_By(slot);
        cell.Disguise_Sensed_By(slot);
        cell.Cloaked_By(slot);
        Require(!game.Kill_Count(house, id, false) && !game.Kill_Count(house, id, true) &&
                !cell.Is_Sensed(slot) && !cell.Is_Disguise_Sensed(slot) && !cell.Is_Cloaked(slot),
                "invalid house ID stored cell or kill data");
        cell.Unsensed_By(slot);
        cell.Disguise_Unsensed_By(slot);
        cell.Uncloaked_By(slot);
    }
    auto high = static_cast<HousesType>(127);
    cell.Sensed_By(high);
    cell.Disguise_Sensed_By(high);
    cell.Cloaked_By(high);
    cell.Set_CellID(Cell(7, 8));
    neighbor.Set_CellID(Cell(5, 8));
    Require(!cell.Is_Sensed(high) && !neighbor.Is_Sensed(high) && !neighbor.Is_Disguise_Sensed(high) &&
            !neighbor.Is_Cloaked(high), "reassigned cell inherited old sidecar state");
}

void Test_Game_Alliances(World& world)
{
    auto& game = RA2ExtHost::Game();
    auto& source = *world.houses[45];
    for (int id = 0; id < RA2_EXT_MAX_HOUSES; ++id) {
        const auto slot = static_cast<HousesType>(id);
        Require(world.houses[id]->HeapID == slot, "house heap ID mismatch");
        source.Make_Ally(slot, false);
        Require(source.Is_Ally(slot) && game.Is_Ally(45, id), "game and host disagree on added ally");
        if (id < 32) Require(source.Get_Ally_Flags() & (1u << id), "legacy word missing alliance");
    }
    Require(source.Get_Ally_Flags() == UINT32_MAX, "legacy word omitted a low slot");
    auto& other = *world.houses[119];
    Require(!other.Is_Ally(&source), "unilateral alliance became reciprocal");
    other.Make_Ally(&source, false);
    Require(other.Is_Ally(&source), "reciprocal alliance missing");
    source.Make_Enemy(other.HeapID, false);
    Require(!source.Is_Ally(&other) && !other.Is_Ally(&source), "mutual alliance survived Make_Enemy");
    source.Make_Enemy(world.houses[31].get(), false);
    Require(source.Get_Ally_Flags() == 0x7fffffffu && !game.Is_Ally(45, 31), "legacy enemy mismatch");
    source.Make_Ally(HOUSE_NONE, false);
    source.Make_Enemy(static_cast<HousesType>(128), false);
    Require(!source.Is_Ally(HOUSE_NONE) && !source.Is_Ally(static_cast<HousesType>(128)), "invalid ally");

    auto& low = *world.houses[0];
    low.Make_Ally(world.houses[31].get(), false);
    world.houses[31].reset();
    Require(!low.Is_Ally(static_cast<HousesType>(31)) && low.Get_Ally_Flags() == 0,
            "destroyed low house still present in a live legacy word");
    world.houses[127]->Make_Ally(&source, false);
    world.houses[127].reset();
    Require(!source.Is_Ally(static_cast<HousesType>(127)), "destroyed high house still allied");
    Require(!game.Is_Ally(127, 45), "destroyed high house kept its outgoing row");

    INIClass ini;
    ini.Put_Int("MultiThreading", "EnableExtendedHouses", 0);
    ini.Put_Int("MultiThreading", "ExtensionFuelBudget", 37);
    RA2ExtHost::Configure_From_INI(ini);
    low.Make_Ally(other.HeapID, false);
    Require(!low.Is_Ally(other.HeapID) && !source.Is_Ally(source.HeapID), "disabled high house accepted");
    const RA2ExtInstruction finish[]{ {RA2_EXT_RET} };
    const auto probe = game.Register_Bytecode(RA2_EXT_SIM, RA2_EXT_EVENT_MASK(RA2_EXT_ON_SCENARIO_START), finish);
    Require(probe != 0, "failed to register configuration probe");
    game.Dispatch({RA2_EXT_ON_SCENARIO_START});
    Require(game.Module_State(probe).fuel_remaining == 36, "configured extension budget ignored");
    INIClass defaults;
    RA2ExtHost::Configure_From_INI(defaults);
    Require(RA2ExtHost::Is_Extended_Houses_Enabled(), "default did not enable extended houses");
    game.Dispatch({RA2_EXT_ON_SCENARIO_START});
    Require(game.Module_State(probe).fuel_remaining == 99999, "wrong default extension budget");
}

struct ReleaseStream {
    void operator()(IStream* stream) const { stream->Release(); }
};

auto Save(HouseClass& house)
{
    IStream* stream = nullptr;
    Require(CreateStreamOnHGlobal(nullptr, TRUE, &stream) == S_OK, "could not create memory stream");
    std::unique_ptr<IStream, ReleaseStream> result(stream);
    Require(house.Save(stream, FALSE) == S_OK, "house save failed");
    return result;
}

uint64_t Seek(IStream* stream, DWORD origin, int64_t offset = 0)
{
    LARGE_INTEGER position{};
    position.QuadPart = offset;
    ULARGE_INTEGER new_position{};
    Require(stream->Seek(position, origin, &new_position) == S_OK, "could not seek save stream");
    return new_position.QuadPart;
}

HRESULT Reload(HouseClass& house, IStream* stream)
{
    Seek(stream, STREAM_SEEK_SET);
    const auto result = house.Load(stream);
    Swizzler.Discard();
    return result;
}

void Test_Saves(World& world)
{
    auto& house = *world.houses[24];
    house.Class = nullptr;
    auto& game = RA2ExtHost::Game();
    game.Set_Ally(24, 9, true);
    auto legacy = Save(house);
    const auto legacy_size = Seek(legacy.get(), STREAM_SEEK_END);
    // This empty retail fixture has three base lists, twelve empty counters, sixteen house lists and the AI flag.
    constexpr size_t empty_records = (3 + 2 * 12 + 16 + 1) * sizeof(int);
    const auto address = reinterpret_cast<uintptr_t>(&house);
    std::vector<unsigned char> expected(sizeof(address) + sizeof(house) + sizeof(house.Base) + empty_records);
    std::memcpy(expected.data(), &address, sizeof(address));
    std::memcpy(expected.data() + sizeof(address), &house, sizeof(house));
    std::memcpy(expected.data() + sizeof(address) + sizeof(house), &house.Base, sizeof(house.Base));
    std::vector<unsigned char> actual(expected.size());
    Seek(legacy.get(), STREAM_SEEK_SET);
    Require(legacy_size == expected.size() &&
            legacy->Read(actual.data(), static_cast<ULONG>(actual.size()), nullptr) == S_OK && actual == expected,
            "standard house differs from the retail record bytes");
    for (int id : {38, 93, 119}) game.Set_Ally(24, id, true);
    auto extended = Save(house);
    const auto extended_size = Seek(extended.get(), STREAM_SEEK_END);
    Require(extended_size == legacy_size + 20, "wrong versioned alliance trailer length");
    const uint64_t next_object = 0x1032747698badcfeull;
    Require(legacy->Write(&next_object, sizeof(next_object), nullptr) == S_OK &&
            extended->Write(&next_object, sizeof(next_object), nullptr) == S_OK, "could not append next object");
    Seek(extended.get(), STREAM_SEEK_SET, legacy_size - sizeof(uint32_t));
    uint32_t has_ai = 99;
    Require(extended->Read(&has_ai, sizeof(has_ai), nullptr) == S_OK && !has_ai,
            "extended alliances changed the standard AI-present flag");
    game.Restore_Alliance_Row(24, {});
    Require(Reload(house, extended.get()) == S_OK && Seek(extended.get(), STREAM_SEEK_CUR) == extended_size,
            "extended stream did not reload at its object boundary");
    for (int id : {9, 38, 93, 119}) {
        Require(house.Is_Ally(static_cast<HousesType>(id)) && game.Is_Ally(24, id), "saved alliance lost");
    }
    Require(Reload(house, legacy.get()) == S_OK && house.Get_Ally_Flags() == (1u << 9) &&
            !game.Is_Ally(24, 119) && Seek(legacy.get(), STREAM_SEEK_CUR) == legacy_size,
            "legacy load retained high bits or consumed the following object");

    ULARGE_INTEGER shortened{};
    shortened.QuadPart = extended_size - 1;
    Require(extended->SetSize(shortened) == S_OK, "could not shorten test stream");
    Require(Reload(house, extended.get()) == STG_E_READFAULT, "accepted truncated extended row");

    Seek(legacy.get(), STREAM_SEEK_SET, legacy_size - sizeof(uint32_t));
    has_ai = 1;
    Require(legacy->Write(&has_ai, sizeof(has_ai), nullptr) == S_OK &&
            legacy->Write(&CLSID_NULL, sizeof(CLSID_NULL), nullptr) == S_OK, "failed to prepare legacy AI flag");
    const auto after_class_id = Seek(legacy.get(), STREAM_SEEK_CUR);
    Require(FAILED(Reload(house, legacy.get())) && Seek(legacy.get(), STREAM_SEEK_CUR) == after_class_id,
            "legacy AI flag did not consume an OLE class ID");
    house.Class = world.country;
}

void Test_Sparse_Load()
{
    auto& game = RA2ExtHost::Game();
    const auto saved = static_cast<HousesType>(127);
    auto candidate = std::make_unique<HouseClass>();
    const auto provisional = candidate->HeapID;
    Require(provisional >= 0 && provisional < 32, "expected a free low provisional ID");
    candidate->HeapID = saved;
    auto stream = Save(*candidate);
    candidate->HeapID = provisional;
    game.Set_Ally(60, provisional, true);
    game.Set_Ally(60, saved, true);
    Require(Reload(*candidate, stream.get()) == S_OK && candidate->HeapID == saved &&
            game.Is_Ally(60, provisional) && game.Is_Ally(60, saved),
            "sparse load erased an incoming alliance");
    game.Set_Ally(provisional, 3, true);
    Require(!(candidate->Get_Ally_Flags() & (1u << 3)), "provisional row still writes to the loaded house");
    game.Set_Ally(saved, 8, true);
    Require(candidate->Get_Ally_Flags() & (1u << 8), "loaded house did not bind its real ID");
    candidate.reset();
    Require(!game.Is_Ally(60, saved) && game.Is_Ally(60, provisional), "teardown cleared the wrong incoming column");

    candidate = std::make_unique<HouseClass>();
    Require(candidate->HeapID == provisional, "provisional ID could not be reused");
    ULARGE_INTEGER length{};
    length.QuadPart = Seek(stream.get(), STREAM_SEEK_END) - 1;
    Require(stream->SetSize(length) == S_OK && FAILED(Reload(*candidate, stream.get())), "truncated sparse load succeeded");
    const auto low = candidate->Get_Ally_Flags();
    game.Set_Ally(provisional, 6, true);
    game.Set_Ally(saved, 7, true);
    Require(candidate->Get_Ally_Flags() == low, "failed load retained an address in the old or new mirror slot");

    const size_t raw_house = sizeof(uintptr_t) + sizeof(HouseClass);
    const size_t raw_base = raw_house + sizeof(BaseClass);
    for (const auto cut : {raw_base + 4 * sizeof(int) + 1, raw_base - 1, raw_house - 1}) {
        candidate.reset();
        candidate = std::make_unique<HouseClass>();
        Require(candidate->HeapID == provisional, "failed load did not release its provisional slot");
        length.QuadPart = cut;
        Require(stream->SetSize(length) == S_OK && FAILED(Reload(*candidate, stream.get())),
                "short counter, base or house image was accepted");
        const auto before = candidate->Get_Ally_Flags();
        game.Set_Ally(provisional, 10, true);
        Require(candidate->Get_Ally_Flags() == before, "partial image load left its original mirror bound");
    }
}

void Test_Mirror_Detachment()
{
    RA2ExtHost host;
    unsigned word = 0, other = 0;
    host.On_House_Init(9, word);
    host.On_House_Init(12, other);
    host.Set_Ally(12, 9, true);
    host.Detach_House_Mirror(&word);
    host.Set_Ally(9, 6, true);
    host.On_House_Init(80, word);
    Require(word == 0 && host.Is_Ally(12, 9), "address-only detachment changed a live word or incoming column");
    host.Set_Ally(80, 2, true);
    Require(word == 4 && other == (1u << 9), "rebound mirror does not track its final row");
}

void Test_Extended_Alliance_Flag()
{
    auto& game = RA2ExtHost::Game();
    RA2ExtHost isolated;
    unsigned legacy = 0;
    game.On_House_Init(31, legacy);
    game.Set_Ally(31, 30, true);
    isolated.Set_Ally(31, 32, true);
    Require(!game.Has_Extended_Alliances(), "legacy game or separate host enabled extended alliance capture");
    game.Restore_Alliance_Row(31, {UINT64_C(1) << 32, 0});
    game.Set_Ally(31, 32, false);
    isolated.Reset_Scenario_State();
    Require(game.Has_Extended_Alliances(), "restored extended row lost its scenario flag");
    game.Reset_Scenario_State();
    Require(!game.Has_Extended_Alliances(), "scenario reset retained extended alliances");
    game.On_House_Init(127, legacy);
    Require(game.Has_Extended_Alliances(), "high house did not enable extended alliance capture");
    game.Reset_Scenario_State();
}

struct Simulation {
    unsigned first_word = 0;
    unsigned second_word = 0;
    RA2ExtHost host;
    UnitClass& unit;
    RA2ExtHandle first, second, actor;

    explicit Simulation(World& world) : unit(world.Add_Unit())
    {
        host.On_House_Init(45, first_word);
        host.On_House_Init(119, second_word);
        first = host.Bind_Entity(45, *world.houses[45]);
        second = host.Bind_Entity(119, *world.houses[119]);
        actor = host.Bind_Entity(7, unit);
        Require(first && second && actor, "could not bind live engine objects");
    }

    int64_t Read(RA2ExtHandle handle, RA2ExtProperty prop)
    {
        int64_t value;
        Require(host.Read_Property(handle, prop, value) == RA2_EXT_OK, "live property read failed");
        return value;
    }
};

RA2ExtResult stale_read, fresh_read;
int64_t fresh_strength;

RA2ExtResult RA2_EXT_CALL Read_Reused_Slot(const RA2ExtAPI* api, RA2ExtContext context, const RA2ExtEvent* event)
{
    int64_t discarded = 0;
    stale_read = api->get_prop(context, event->subject, RA2_EXT_PROP_STRENGTH, &discarded);
    fresh_read = api->get_prop(context, event->other, RA2_EXT_PROP_STRENGTH, &fresh_strength);
    return RA2_EXT_OK;
}

void Test_Handles(World& world)
{
    Simulation sim(world);
    Require((sim.actor >> 32) && ((sim.actor >> 24) & 255) == RA2_EXT_UNIT &&
            (sim.actor & 0x00ffffffu) == 7, "wrong handle layout");
    Require(sim.Read(sim.actor, RA2_EXT_PROP_STRENGTH) == 80 &&
            sim.Read(sim.actor, RA2_EXT_PROP_MAX_STRENGTH) == 200 &&
            sim.Read(sim.actor, RA2_EXT_PROP_COORD_X) == -32 &&
            sim.Read(sim.actor, RA2_EXT_PROP_COORD_Y) == 72 &&
            sim.Read(sim.actor, RA2_EXT_PROP_COORD_Z) == 5 &&
            sim.Read(sim.actor, RA2_EXT_PROP_MISSION) == MISSION_GUARD &&
            uint64_t(sim.Read(sim.actor, RA2_EXT_PROP_OWNER_HANDLE)) == sim.first,
            "unit properties or owner did not match the game");
    world.houses[45]->Credits = 501;
    Require(sim.Read(sim.first, RA2_EXT_PROP_HOUSE_CREDITS) == 501, "house credits read mismatch");
    Require(!sim.host.Is_Ally(45, 31), "unexpected initial legacy bit");
    sim.first_word |= uint32_t{1} << 31;
    Require(sim.host.Is_Ally(45, 31), "direct edit of legacy word invisible to host");
    sim.host.Set_Ally(45, 31, false);
    Require(!sim.first_word, "host failed to clear legacy bit");
    int64_t value;
    sim.unit.IsInLimbo = true;
    Require(sim.host.Read_Property(sim.actor, RA2_EXT_PROP_STRENGTH, value) == RA2_EXT_ERR_STALE_HANDLE,
            "limbo handle resolved");
    sim.unit.IsInLimbo = false;
    sim.host.Invalidate_Entity(RA2_EXT_UNIT, 7);
    auto& replacement = world.Add_Unit();
    replacement.Strength = 57;
    auto fresh = sim.host.Bind_Entity(7, replacement);
    Require((fresh >> 32) > (sim.actor >> 32) && sim.Read(fresh, RA2_EXT_PROP_STRENGTH) == 57,
            "reused slot did not receive a fresh creation serial");
    for (auto stale : {sim.actor, fresh ^ (RA2ExtHandle{1} << 24), fresh ^ RA2ExtHandle{1}}) {
        Require(sim.host.Read_Property(stale, RA2_EXT_PROP_STRENGTH, value) == RA2_EXT_ERR_STALE_HANDLE,
                "stale or mismatched handle accepted");
    }
    const RA2ExtModuleDesc probe{RA2_EXT_ABI_VERSION, sizeof(probe), RA2_EXT_CLIENT_READ_ONLY,
                                 RA2_EXT_EVENT_MASK(RA2_EXT_ON_TICK), Read_Reused_Slot};
    const auto id = sim.host.Register_Module(probe);
    sim.host.Dispatch({RA2_EXT_ON_TICK, 0, 12, sim.actor, fresh});
    Require(id && stale_read == RA2_EXT_ERR_STALE_HANDLE && fresh_read == RA2_EXT_OK && fresh_strength == 57,
            "native get_prop failed to distinguish a reused slot");
}

constexpr RA2ExtInstruction Instruction(uint8_t op, uint8_t a = 0, uint8_t b = 0,
                                        uint8_t c = 0, int64_t imm = 0)
{
    return {op, a, b, c, 0, imm};
}

constexpr RA2ExtInstruction Load(uint8_t reg, int64_t value)
{
    return Instruction(RA2_EXT_LOAD_IMM, reg, 0, 0, value);
}

constexpr RA2ExtInstruction Call(uint8_t result, uint8_t args, int service)
{
    return Instruction(RA2_EXT_CALL_HOST, result, args, 0, service);
}

void Test_Game_Diplomacy(World& world)
{
    auto& game = RA2ExtHost::Game();
    auto& source = *world.houses[39];
    auto& target = *world.houses[113];
    auto from = game.Bind_Entity(source.HeapID, source);
    auto to = game.Bind_Entity(target.HeapID, target);
    Require(from && to, "could not bind diplomacy test houses");
    const std::array code{Call(3, 0, RA2_EXT_SET_ALLY), Instruction(RA2_EXT_RET)};
    auto module = game.Register_Bytecode(RA2_EXT_SIM, RA2_EXT_EVENT_MASK(RA2_EXT_ON_TICK), code);
    source.Enemy = target.HeapID;
    game.Dispatch({RA2_EXT_ON_TICK, 0, 1, from, to, 1});
    Require(module && game.Module_State(module).result == RA2_EXT_OK &&
            source.Is_Ally(&target) && source.Enemy == HOUSE_NONE, "SIM alliance skipped engine enemy cleanup");
    target.Make_Ally(&source, false);
    game.Dispatch({RA2_EXT_ON_TICK, 0, 2, from, to, 0});
    Require(game.Module_State(module).result == RA2_EXT_OK && !source.Is_Ally(&target) && !target.Is_Ally(&source),
            "SIM alliance break skipped engine reciprocal enemy handling");
}

constexpr auto program = std::array{
    Instruction(RA2_EXT_ADD, 3, 0, 15), Load(4, RA2_EXT_PROP_STRENGTH),
    Call(5, 3, RA2_EXT_GET_PROP), Load(6, 2), Load(7, 8), Call(8, 6, RA2_EXT_RANDOM_RANGED),
    Instruction(RA2_EXT_ADD, 5, 5, 8), Call(9, 3, RA2_EXT_SET_PROP), Call(9, 3, RA2_EXT_GET_PROP),
    Instruction(RA2_EXT_CMP_EQ, 9, 9, 5), Instruction(RA2_EXT_JZ, 9, 0, 0, 7),
    Instruction(RA2_EXT_ADD, 10, 2, 15), Instruction(RA2_EXT_ADD, 11, 1, 15), Load(12, 1),
    Call(13, 10, RA2_EXT_SET_ALLY), Call(13, 10, RA2_EXT_IS_ALLY), Instruction(RA2_EXT_JZ, 13, 0, 0, 1),
    Instruction(RA2_EXT_RET), Instruction(RA2_EXT_JMP, 0, 0, 0, -1)
};

RA2ExtEvent Event(const Simulation& sim, RA2ExtEventKind kind, uint64_t tick)
{
    return {kind, 0, tick, sim.actor, sim.second, std::bit_cast<int64_t>(sim.first)};
}

void Test_Determinism(World& world)
{
    Simulation left(world), right(world);
    constexpr uint32_t budget = 31;
    for (auto* sim : {&left, &right}) {
        sim->host.Set_Fuel_Budget(budget);
        auto id = sim->host.Register_Bytecode(RA2_EXT_SIM, RA2_EXT_EVENT_MASK(RA2_EXT_ON_TICK), program);
        Require(id != 0, "valid VM module rejected");
        sim->host.Dispatch(Event(*sim, RA2_EXT_ON_TICK, 91));
        auto state = sim->host.Module_State(id);
        Require(!state.disabled && state.result == RA2_EXT_OK &&
                state.fuel_remaining == budget - (program.size() - 1 + 6), "wrong VM fuel or error");
        Require(sim->unit.Strength >= 82 && sim->unit.Strength <= 88, "VM failed to commit strength");
        Require(sim->host.Is_Ally(45, 119) && !sim->host.Is_Ally(119, 45), "VM alliance mismatch");
    }
    Require(left.unit.Strength == right.unit.Strength, "VM peers diverged");
}

void Test_Faults(World& world)
{
    Simulation failed(world), control(world);
    const auto loop = Instruction(RA2_EXT_JMP, 0, 0, 0, -1);
    const auto faults = std::array{
        std::pair{loop, RA2_EXT_ERR_OUT_OF_FUEL},
        std::pair{Instruction(RA2_EXT_DIV_SAFE, 8, 2, 15), RA2_EXT_ERR_DIVIDE_BY_ZERO},
        std::pair{Instruction(255), RA2_EXT_ERR_INVALID_INSTRUCTION},
        std::pair{Instruction(RA2_EXT_JMP, 0, 0, 0, INT64_MAX), RA2_EXT_ERR_BAD_JUMP}
    };
    std::vector<uint32_t> ids;
    constexpr uint32_t budget = 29;
    failed.host.Set_Fuel_Budget(budget);
    for (auto fault : faults) {
        const auto code = std::array{
            Load(4, 11), Load(5, 77), Call(6, 4, RA2_EXT_RANDOM_RANGED),
            Instruction(RA2_EXT_ADD, 7, 0, 15), Load(8, RA2_EXT_PROP_STRENGTH),
            Load(9, 1), Call(9, 7, RA2_EXT_SET_PROP),
            Instruction(RA2_EXT_ADD, 10, 2, 15), Instruction(RA2_EXT_ADD, 11, 1, 15), Load(12, 1),
            Call(13, 10, RA2_EXT_SET_ALLY), fault.first
        };
        ids.push_back(failed.host.Register_Bytecode(RA2_EXT_SIM, RA2_EXT_EVENT_MASK(RA2_EXT_ON_TICK), code));
        Require(ids.back() != 0, "fault test module registration failed");
    }
    failed.host.Dispatch(Event(failed, RA2_EXT_ON_TICK, 17));
    failed.host.Dispatch(Event(failed, RA2_EXT_ON_TICK, 18));
    for (size_t i = 0; i < ids.size(); ++i) {
        const auto state = failed.host.Module_State(ids[i]);
        Require(state.result == faults[i].second && state.disabled && state.fault_tick == 17,
                "module did not retain first fault and tick");
        Require(state.fuel_remaining == (i == 0 ? 0 : budget - 15), "fault fuel accounting mismatch");
    }
    Require(failed.unit.Strength == 80 && !failed.host.Is_Ally(45, 119), "fault left staged edits");
    const auto damaged = RA2_EXT_EVENT_MASK(RA2_EXT_ON_DAMAGE);
    auto recovered = failed.host.Register_Bytecode(RA2_EXT_SIM, damaged, program);
    auto reference = control.host.Register_Bytecode(RA2_EXT_SIM, damaged, program);
    for (uint64_t tick = 19; tick < 23; ++tick) {
        for (auto* sim : {&failed, &control}) {
            sim->host.Dispatch(Event(*sim, RA2_EXT_ON_DAMAGE, tick));
        }
        Require(failed.host.Module_State(recovered).result == RA2_EXT_OK &&
                control.host.Module_State(reference).result == RA2_EXT_OK, "healthy module failed after peer fault");
        Require(failed.unit.Strength == control.unit.Strength, "fault advanced the committed RNG stream");
    }
}

std::vector<int> callback_order;
RA2ExtContext expired_context;
RA2ExtAPI saved_api;

RA2ExtResult RA2_EXT_CALL Observe(const RA2ExtAPI* api, RA2ExtContext context, const RA2ExtEvent* event)
{
    callback_order.push_back(10 + event->kind);
    saved_api = *api;
    expired_context = context;
    int64_t strength;
    uint32_t allied;
    const auto owner = std::bit_cast<RA2ExtHandle>(event->value);
    if (api->get_prop(context, event->subject, RA2_EXT_PROP_STRENGTH, &strength) != RA2_EXT_OK ||
        strength <= 0 || api->is_ally(context, owner, event->other, &allied) != RA2_EXT_OK)
        return RA2_EXT_ERR_CALLBACK;
    return RA2_EXT_OK;
}

RA2ExtResult RA2_EXT_CALL Mutate(const RA2ExtAPI* api, RA2ExtContext context, const RA2ExtEvent* event)
{
    callback_order.push_back(20 + event->kind);
    int32_t random;
    switch (event->kind) {
        case RA2_EXT_ON_SCENARIO_START:
            return api->set_prop(context, event->subject, RA2_EXT_PROP_STRENGTH, 98);
        case RA2_EXT_ON_TICK:
            return api->set_ally(context, std::bit_cast<RA2ExtHandle>(event->value), event->other, 1);
        case RA2_EXT_ON_DAMAGE:
            return api->random_ranged(context, -8, 8, &random);
        default:
            return api->consume_fuel(context, 200);
    }
}

void Test_Callbacks(World& world)
{
    Simulation sim(world);
    sim.host.Set_Fuel_Budget(17);
    RA2ExtModuleDesc desc{RA2_EXT_ABI_VERSION, sizeof(desc), RA2_EXT_CLIENT_READ_ONLY, 15, Observe};
    auto observer = sim.host.Register_Module(desc);
    Require(observer != 0, "could not register native observer");
    for (uint32_t kind = 0; kind <= RA2_EXT_ON_DESTROY; ++kind) {
        callback_order.clear();
        desc.event_mask = RA2_EXT_EVENT_MASK(kind);
        desc.callback = Mutate;
        desc.authority = RA2_EXT_CLIENT_READ_ONLY;
        auto client = sim.host.Register_Module(desc);
        desc.authority = RA2_EXT_SIM;
        auto writer = sim.host.Register_Module(desc);
        Require(client && writer, "valid native callback rejected");
        sim.host.Dispatch(Event(sim, kind, 42));
        Require(callback_order == std::vector<int>{int(10 + kind), int(20 + kind), int(20 + kind)},
                "callback event filter or registration order mismatch");
        Require(sim.host.Module_State(observer).result == RA2_EXT_OK &&
                sim.host.Module_State(observer).fuel_remaining == 14, "read-only callback read or fuel mismatch");
        const auto denied = sim.host.Module_State(client);
        const auto written = sim.host.Module_State(writer);
        if (kind < RA2_EXT_ON_DESTROY) {
            Require(denied.disabled && denied.result == RA2_EXT_ERR_PERMISSION_DENIED,
                    "client mutation or RNG accepted");
            Require(!written.disabled && written.result == RA2_EXT_OK && written.fuel_remaining == 15,
                    "simulation mutation or RNG rejected");
        } else {
            Require(denied.result == RA2_EXT_ERR_OUT_OF_FUEL && written.result == RA2_EXT_ERR_OUT_OF_FUEL &&
                    written.fault_tick == 42 && written.fuel_remaining == 0, "native fuel limit ignored");
        }
    }
    Require(sim.unit.Strength == 98 && sim.host.Is_Ally(45, 119), "native callback edits missing");
    int64_t unused;
    Require(saved_api.get_prop(expired_context, sim.actor, RA2_EXT_PROP_STRENGTH, &unused) != RA2_EXT_OK,
            "expired callback capability remained usable");
}

std::vector<RA2ExtEvent> delivered;
std::vector<int64_t> event_strengths;

RA2ExtResult RA2_EXT_CALL Record_Event(const RA2ExtAPI* api, RA2ExtContext context, const RA2ExtEvent* event)
{
    delivered.push_back(*event);
    if (event->subject) {
        int64_t strength = -1;
        const auto result = api->get_prop(context, event->subject, RA2_EXT_PROP_STRENGTH, &strength);
        event_strengths.push_back(strength);
        return result;
    }
    return RA2_EXT_OK;
}

void Test_Game_Events(World& world)
{
    RA2ExtHost host;
    auto& unit = world.Add_Unit();
    Units.Add(&unit);
    const RA2ExtModuleDesc desc{RA2_EXT_ABI_VERSION, sizeof(desc), RA2_EXT_CLIENT_READ_ONLY, 15, Record_Event};
    Require(host.Register_Module(desc) != 0, "could not register live observer");
    host.Game_Tick(5);
    host.Game_Tick(5);
    Require(delivered.size() == 2 && delivered[0].kind == RA2_EXT_ON_SCENARIO_START &&
            delivered[1].kind == RA2_EXT_ON_TICK, "duplicate start or tick in one frame");
    unit.Strength -= 13;
    host.Game_Tick(6);
    Require(delivered.size() == 4 && delivered[2].kind == RA2_EXT_ON_DAMAGE && delivered[2].value == 13 &&
            delivered[2].tick == 6 && delivered[3].kind == RA2_EXT_ON_TICK, "missing live damage");
    const auto subject = delivered[2].subject;
    int64_t strength = 0;
    Require(host.Read_Property(subject, RA2_EXT_PROP_STRENGTH, strength) == RA2_EXT_OK && strength == 67,
            "damage subject did not resolve to the live unit");
    unit.Strength = 0;
    host.Game_Destroy(unit, 7);
    host.Game_Destroy(unit, 7);
    Units.Delete(&unit);
    host.Game_Tick(7);
    Require(delivered.size() == 7 && delivered[4].kind == RA2_EXT_ON_DAMAGE && delivered[4].value == 67 &&
            delivered[5].kind == RA2_EXT_ON_DESTROY && delivered[5].subject == subject && delivered[5].tick == 7 &&
            delivered[6].kind == RA2_EXT_ON_TICK && event_strengths == std::vector<int64_t>{67, 0, 0},
            "terminal damage or destroy did not expose the final strength in order");
    Require(host.Read_Property(subject, RA2_EXT_PROP_STRENGTH, strength) == RA2_EXT_ERR_STALE_HANDLE,
            "destroyed event subject remained valid");
}

void Test_Event_Masks(World& world)
{
    auto& unit = world.Add_Unit();
    Units.Add(&unit);
    const uint32_t damage = RA2_EXT_EVENT_MASK(RA2_EXT_ON_DAMAGE), tick = RA2_EXT_EVENT_MASK(RA2_EXT_ON_TICK);
    for (int mode = 0; mode < 3; ++mode) {
        RA2ExtHost host;
        if (mode) {
            const RA2ExtInstruction code[]{Instruction(mode == 1 ? RA2_EXT_RET : 255)};
            const auto module = host.Register_Bytecode(RA2_EXT_SIM, mode == 1 ? tick : damage | tick, code);
            Require(module != 0, "fast path test registration failed");
            if (mode == 2) {
                host.Dispatch({RA2_EXT_ON_TICK, 0, 2});
                Require(host.Module_State(module).disabled, "fast path test module did not fault");
            }
        }
        host.Game_Tick(3);
        auto bound = host.Bind_Entity(704, unit);
        Require((bound >> 32) == 1, "host bound actors without an enabled damage observer");
    }
    for (auto kind : {RA2_EXT_ON_DAMAGE, RA2_EXT_ON_DESTROY}) {
        RA2ExtHost host;
        delivered.clear();
        event_strengths.clear();
        const RA2ExtModuleDesc desc{RA2_EXT_ABI_VERSION, sizeof(desc), RA2_EXT_CLIENT_READ_ONLY,
                                    RA2_EXT_EVENT_MASK(kind), Record_Event};
        auto observer = host.Register_Module(desc);
        unit.Strength = 37;
        host.Game_Tick(8);
        unit.Strength = 0;
        host.Game_Destroy(unit, 9);
        Require(observer && delivered.size() == 1 && delivered.front().kind == kind &&
                event_strengths == std::vector<int64_t>{0}, "single-event subscriber could not read the dying unit");
        int64_t strength;
        Require(host.Read_Property(delivered.front().subject, RA2_EXT_PROP_STRENGTH, strength) == RA2_EXT_ERR_STALE_HANDLE,
                "single-event terminal handle outlived its callback");
    }
    Units.Delete(&unit);
}

std::vector<int32_t> random_draws;

RA2ExtResult RA2_EXT_CALL Draw_Random(const RA2ExtAPI* api, RA2ExtContext context, const RA2ExtEvent*)
{
    int32_t sample;
    const auto status = api->random_ranged(context, 0, 1000000000, &sample);
    if (status == RA2_EXT_OK) random_draws.push_back(sample);
    return status;
}

void Test_Scenario_Reset()
{
    RA2ExtHost host;
    const uint32_t ticks = RA2_EXT_EVENT_MASK(RA2_EXT_ON_TICK);
    const RA2ExtInstruction fail[]{Instruction(255)};
    const auto broken = host.Register_Bytecode(RA2_EXT_SIM, ticks, fail);
    const RA2ExtModuleDesc desc{RA2_EXT_ABI_VERSION, sizeof(desc), RA2_EXT_SIM, ticks, Draw_Random};
    Require(broken && host.Register_Module(desc), "could not register scenario observers");
    const int previous_seed = Seed;
    for (int seed : {1234, 1234, 9001}) {
        Seed = seed;
        host.Reset_Scenario_State();
        auto state = host.Module_State(broken);
        Require(!state.disabled && state.fault_tick == 0 && state.result == RA2_EXT_OK,
                "new scenario retained module fault state");
        host.Game_Tick(4);
        host.Game_Tick(5);
        state = host.Module_State(broken);
        Require(state.disabled && state.fault_tick == 4, "new scenario failed to reenable its faulting module");
    }
    Seed = previous_seed;
    Require(random_draws.size() == 6 && random_draws[0] == random_draws[2] && random_draws[1] == random_draws[3] &&
            (random_draws[0] != random_draws[4] || random_draws[1] != random_draws[5]),
            "scenario RNG failed to restart from its scenario seed");
}

void Test_Last_House_Reset(World& world)
{
    auto& game = RA2ExtHost::Game();
    const RA2ExtInstruction bad[]{Instruction(255)};
    const auto broken = game.Register_Bytecode(RA2_EXT_SIM, RA2_EXT_EVENT_MASK(RA2_EXT_ON_SCENARIO_START), bad);
    game.Dispatch({RA2_EXT_ON_SCENARIO_START, 0, 100});
    Require(broken && game.Module_State(broken).disabled, "teardown observer failed to fault");
    CellClass cell;
    cell.Set_CellID(Cell(17, 43));
    auto high = static_cast<HousesType>(127);
    cell.Sensed_By(high);
    for (auto& house : world.houses) house.reset();
    const auto state = game.Module_State(broken);
    Require(Houses.Count() == 0 && !state.disabled && state.fault_tick == 0 && !cell.Is_Sensed(high),
            "last-house teardown retained a module fault or cell sidecar");
}

void Test_First_Hit(World& world)
{
    RA2ExtHost host;
    const uint32_t mask = RA2_EXT_EVENT_MASK(RA2_EXT_ON_DAMAGE) | RA2_EXT_EVENT_MASK(RA2_EXT_ON_DESTROY);
    const RA2ExtModuleDesc desc{RA2_EXT_ABI_VERSION, sizeof(desc), RA2_EXT_CLIENT_READ_ONLY, mask, Record_Event};
    Require(host.Register_Module(desc) != 0, "first-hit observer registration failed");
    delivered.clear();
    event_strengths.clear();
    auto& unit = world.Add_Unit();
    Units.Add(&unit);
    host.Observe_Before_Damage(unit);
    unit.Strength = 35;
    host.Observe_Before_Damage(unit);
    unit.Strength = 0;
    host.Game_Detach(unit, 12);
    Require(delivered.size() == 2 && delivered[0].kind == RA2_EXT_ON_DAMAGE && delivered[0].value == 80 &&
            delivered[1].kind == RA2_EXT_ON_DESTROY && event_strengths == std::vector<int64_t>{0, 0},
            "first-frame kill lost its original damage baseline");
    Units.Delete(&unit);

    auto* building = world.Uninitialized_Engine_Object<BuildingClass>();
    building->ID = Scen->Get_Unique_ID();
    building->Strength = 60;
    building->IsActive = true;
    building->IsInLimbo = false;
    Buildings.Add(building);
    host.Observe_Before_Damage(*building);
    building->Strength = 0;
    host.Game_Detach(*building, 13);
    Require(delivered.size() == 2, "temporary zero strength retired a delay-kill building");
    building->Strength = 1;
    host.Game_Tick(13);
    Require(delivered.size() == 3 && delivered.back().kind == RA2_EXT_ON_DAMAGE && delivered.back().value == 59 &&
            event_strengths.back() == 1, "surviving delay-kill building lost damage tracking");
    building->Strength = 0;
    host.Game_Destroy(*building, 14);
    Require(delivered.size() == 5 && delivered[3].kind == RA2_EXT_ON_DAMAGE && delivered[3].value == 1 &&
            delivered[4].kind == RA2_EXT_ON_DESTROY, "delayed explosion did not retire the building");
    Buildings.Delete(building);
    delivered.clear();
    event_strengths.clear();
}

void Test_Pending_Destroy(World& world)
{
    RA2ExtHost host;
    const RA2ExtModuleDesc desc{RA2_EXT_ABI_VERSION, sizeof(desc), RA2_EXT_CLIENT_READ_ONLY,
                                RA2_EXT_EVENT_MASK(RA2_EXT_ON_DESTROY), Record_Event};
    const auto observer = host.Register_Module(desc);
    delivered.clear();
    event_strengths.clear();
    auto& unit = world.Add_Unit();
    Units.Add(&unit);
    host.Game_Tick(20);
    host.Game_Detach(unit, 20);
    unit.IsInLimbo = true;
    host.Game_Tick(21);
    Require(delivered.empty(), "temporary limbo triggered destruction");

    unit.IsInLimbo = false;
    unit.Strength = 65;
    host.Game_Detach(unit, 21);
    host.Game_Detach(unit, 21);
    unit.ID = Scen->Get_Unique_ID();
    unit.Strength = 99;
    host.Game_Tick(22);
    Require(delivered.size() == 1 && delivered.front().tick == 21 && event_strengths.back() == 65,
            "reused unit address lost or duplicated its positive-strength removal");
    Units.Delete(&unit);

    auto* bullet = world.Uninitialized_Engine_Object<BulletClass>();
    bullet->ID = Scen->Get_Unique_ID();
    bullet->Strength = 37;
    Bullets.Add(bullet);
    host.Game_Detach(*bullet, 22);
    Bullets.Delete(bullet);
    world.storage.pop_back();
    host.Game_Tick(23);
    int64_t strength;
    Require(delivered.size() == 2 && delivered.back().tick == 22 && event_strengths.back() == 37 &&
            !host.Module_State(observer).disabled &&
            host.Read_Property(delivered.back().subject, RA2_EXT_PROP_STRENGTH, strength) == RA2_EXT_ERR_STALE_HANDLE,
            "deleted bullet did not expose its final strength only during destruction");
    delivered.clear();
    event_strengths.clear();
}

} // namespace

int __cdecl main()
{
    try {
        Test_Floats();
        Test_Extended_Alliance_Flag();
        World world;
        Test_House_Boundaries(world);
        Test_Game_Alliances(world);
        Test_Saves(world);
        Test_Sparse_Load();
        Test_Mirror_Detachment();
        Test_Game_Diplomacy(world);
        Test_Handles(world);
        Test_Determinism(world);
        Test_Faults(world);
        Test_Callbacks(world);
        Test_First_Hit(world);
        Test_Pending_Destroy(world);
        Test_Game_Events(world);
        Test_Event_Masks(world);
        Test_Scenario_Reset();
        Test_Last_House_Reset(world);
        std::puts("Extended houses, live handles, deterministic VM and callback checks passed.");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
