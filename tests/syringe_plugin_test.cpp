// SPDX-License-Identifier: MIT

#include "syringe_plugin.h"
#include "mt_runtime.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>

#ifdef _M_IX86
#include "always.h"
#include "vectornorm.h"
#include "dialog.h"
#include "geometry.h"
#include "techno.h"
#include "infantry.h"
#include "infatype.h"

static_assert(offsetof(ObjectClass, Strength) == 0x6C && offsetof(ObjectClass, IsInLimbo) == 0x81);
static_assert(offsetof(ObjectClass, Layer) == 0x94 && offsetof(ObjectClass, Position) == 0x9C);
static_assert(offsetof(TechnoClass, House) == 0x21C && offsetof(TechnoClass, Berzerk) == 0x298);
static_assert(offsetof(TechnoTypeClass, AttackFriendlies) == 0x6C0 && offsetof(InfantryClass, Class) == 0x6C0);
static_assert(offsetof(InfantryTypeClass, IsEngineer) == 0xEC3);
static_assert(offsetof(HouseClass, HeapID) == 0x30 && offsetof(HouseClass, Enemy) == 0x5600);
#endif

namespace fs = std::filesystem;
using namespace ra2mt;

namespace {

void Require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

struct House { int id; };
struct Techno {
    int house, layer, strength, x, y, threat;
    bool limbo;
};

struct Battle {
    std::array<House, 4> houses{{{0}, {1}, {2}, {3}}};
    std::vector<Techno> units;
    int enemy = 2;
    unsigned allies = 2;
    bool healing = false, engineer = false, attack_friends = false, berserk = false, controlled = false;
    bool allies_only = false, enemy_only = false, hooked = false, mutate = false;
    BestTarget<int> best{-2, 4};
    std::vector<int> calls;
    std::thread::id main = std::this_thread::get_id();

    int Count() const { return static_cast<int>(units.size()); }
    int ObjectAt(int i) const { return i; }
    GroundCandidate Describe(int i) const {
        auto &u = units[i];
        return {houses[u.house].id, u.x, u.y, u.layer == 2, u.limbo, u.strength == 0};
    }
    std::optional<GroundRelations> Relations() const {
        return GroundRelations::For(0, allies, allies_only, enemy_only, enemy);
    }
    bool AllowsFriendly() const {
        return healing || engineer || attack_friends || berserk || controlled;
    }
    void Score(int i) {
        Require(std::this_thread::get_id() == main, "scoring callback ran on a worker");
        calls.push_back(i);
        best.Consider(i, [&](int j, int &value) {
            auto u = units[j];
            if (mutate && calls.size() == 1) {
                units[4].house = 2;
                units[6].layer = 3;
                allies |= 1u << 3;
                units.push_back({2, 2, 1, 0, 0, 200, false});
            }
            if (!hooked && (u.limbo || u.strength == 0)) return false;
            value = hooked && u.limbo ? 100 : u.threat;
            return value >= 0;
        });
    }

    void RetailLoop() {
        for (int i = 0; i < Count(); ++i) {
            auto &u = units[i];
            int owner = houses[u.house].id;
            bool ally = owner == 0 || (allies & (1u << owner));
            if (ally && !healing && !engineer && !attack_friends && !berserk && !controlled) continue;
            if (u.layer != 2 || (enemy_only && owner != enemy) || (allies_only && !ally)) continue;
            Score(i);
        }
    }
};

void Targeting() {
    SyringeRegisters regs{};
    OwnerResult(regs, 100, 200, 0x3710, 0x3710, 3, 3, 0);
    Require(regs.EAX == 0x3701 && regs.ECX == 200 && regs.EDX == 100 && regs.EDI == 200, "own house registers");
    OwnerResult(regs, 100, 200, 1, 2, 3, 3, 0);
    Require(regs.EAX == 1 && regs.ECX == 3 && regs.EDX == 100, "equal house IDs");
    OwnerResult(regs, 100, 200, 1, 2, 3, -1, ~0u);
    Require(regs.EAX == 0xFFFFFF00 && regs.ECX == 3 && regs.EDX == 100, "neutral house");
    OwnerResult(regs, 100, 200, 1, 2, 3, 31, 0x80004000);
    Require(regs.EAX == 0x80004001 && regs.ECX == 31 && regs.EDX == 0x80000000, "high alliance bit");
    OwnerResult(regs, 100, 200, 1, 2, 3, 30, 0x80004000);
    Require(regs.EAX == 0x80004000 && regs.ECX == 30 && regs.EDX == 0x40000000, "hostile house");
    Battle setup;
    for (int i = 0; i < 4096; ++i) {
        setup.units.push_back({i % 4, i % 11 == 0 ? 3 : 2, i % 31 == 0 ? 1 : 0,
                               ((i / 8) % 520 - 1) * 256, (i % 300) * 256, (i % 17) - 1, i % 5 == 0});
    }
    GroundIndex index;
    auto serial = [](int n, auto work) { work(0, n); };
    MTRuntime::Configure(4, true, false);
    auto parallel = [](int n, auto work) {
        MTRuntime::Parallel_For(n, 256, [&](int begin, int end, int) { work(begin, end); });
    };
    for (int mode = 0; mode < 96; ++mode) {
        auto game = setup;
        game.healing = mode % 6 == 1;
        game.engineer = mode % 6 == 2;
        game.attack_friends = mode % 6 == 3;
        game.berserk = mode % 6 == 4;
        game.controlled = mode % 6 == 5;
        game.enemy_only = (mode / 6 & 1) != 0;
        game.allies_only = (mode / 6 & 2) != 0;
        game.hooked = (mode / 6 & 4) != 0;
        if (mode / 6 & 8) game.enemy = -1;
        auto reference = game;
        reference.RetailLoop();
        Require(ScanGround(index, game, !game.hooked, !game.hooked, parallel) == game.Count(), "scan incomplete");
        Require(game.best.object == reference.best.object && game.best.score == reference.best.score, "target mismatch");
        auto expected = reference.calls;
        if (!game.hooked) std::erase_if(expected, [&](int i) { return game.units[i].limbo || !game.units[i].strength; });
        Require(game.calls == expected, "scorer order or eligibility mismatch");
        if (!mode) {
            Require(game.calls.size() * 10 < reference.calls.size(), "sparse workload did not reduce scorer calls");
            std::printf("Sparse ground scan: %zu -> %zu scorer calls, winning index %d, score %d\n",
                        reference.calls.size(), game.calls.size(), game.best.object, game.best.score);
        }
    }

    Battle tied;
    tied.units.assign(8, {2, 2, 1, 0, 0, 4, false});
    ScanGround(index, tied, true, true, serial);
    Require(tied.best.object == -2, "equal ground score displaced prior aircraft winner");
    tied.units[1].threat = tied.units[7].threat = 10;
    ScanGround(index, tied, true, true, serial);
    Require(tied.best.object == 1, "later equal ground score won");
    tied.calls.clear();
    tied.best = {-2, 4};
    tied.hooked = tied.mutate = true;
    tied.units[4].house = 1;
    tied.units[2].limbo = true;
    auto ref = tied;
    ref.RetailLoop();
    ScanGround(index, tied, false, false, serial);
    Require(tied.calls == ref.calls && tied.best.object == 8 && ref.best.object == 8,
            "mod callback changed a later candidate or vector allocation");
    Battle sparse;
    sparse.hooked = sparse.mutate = true;
    sparse.units.assign(128, {2, 3, 1, 0, 0, 10, false});
    sparse.units.back().layer = 2;
    auto sparse_ref = sparse;
    sparse_ref.RetailLoop();
    ScanGround(index, sparse, false, false, parallel);
    Require(sparse.calls == sparse_ref.calls && sparse.best.object == 128, "snapshot missed appended candidate");
    MTRuntime::Shutdown();
}

void Presentation() {
    constexpr unsigned w = 168, h = 2160, pitch = 3840 * 2;
    constexpr unsigned x = 3840 - w;
    std::vector<unsigned char> sidebar((w * 2 + 8) * h, 71), primary(pitch * h, 17);
    Pixels16 src{sidebar.data(), w, h, w * 2 + 8}, dst{primary.data(), 3840, h, pitch};
    unsigned submitted = 0;
    auto start = std::chrono::steady_clock::now();
    for (int frame = 0; frame < 120; ++frame) {
        if (frame == 40) sidebar[6 * src.pitch + 16]++;
        if (frame == 60) sidebar[(h - 1) * src.pitch + w * 2 - 1]++;
        if (frame == 80) primary[50 * pitch + x * 2]++;
        bool changed = frame == 0 || frame == 40 || frame == 60 || frame == 80;
        bool skip = SidebarAlreadyVisible(src, dst, x, 0);
        Require(skip != changed, "sidebar change, expose or cursor pixel lost");
        if (!skip) {
            ++submitted;
            for (unsigned y = 0; y < h; ++y)
                std::memcpy(primary.data() + y * pitch + x * 2, sidebar.data() + y * src.pitch, w * 2);
        }
    }
    auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    Require(submitted == 4 && !SidebarAlreadyVisible(src, dst, x + 1, 0), "unexpected clipped copy");
    Require(!SidebarAlreadyVisible({nullptr, w, h, 0}, dst, 0, 0), "unreadable surface accepted");
    std::printf("3840x2160 CPU surfaces, 120 ticks: %u sidebar copies, 116 skipped, %.2f ms\n", submitted, ms);
}

#ifdef _M_IX86
struct FixtureDirectory {
    fs::path original = fs::current_path();
    fs::path path = fs::temp_directory_path() / (L"ra2mt-" + std::to_wstring(GetCurrentProcessId())
                                                 + L"-" + std::to_wstring(GetTickCount64()));
    FixtureDirectory() {
        Require(fs::create_directory(path), "could not create isolated INI directory");
        fs::current_path(path);
    }
    ~FixtureDirectory() {
        fs::current_path(original);
        fs::remove(path / L"RA2MD.INI");
        fs::remove(path / L"RA2MO.INI");
        fs::remove(path);
    }
};

struct Signature {
    unsigned address, size;
    const char *name;
    std::array<unsigned char, 6> bytes;
};
constexpr Signature signatures[] = {
    {0x006F9C7A, 6, "MTGroundScan", {0x8B, 0x15, 0x7C, 0xEC, 0xA8, 0x00}},
    {0x006A73B1, 6, "MTSidebarPresent", {0x8B, 0x0D, 0x00, 0x73, 0x88, 0x00}}
};
struct Interval { unsigned begin, end; };
constexpr Interval protected_sites[] = {
    {0x6F7CA0, 0x6F8960}, {0x6F8EE3, 0x6F8EE9}, {0x6F8F1F, 0x6F8F25}, {0x6F90F8, 0x6F90FE},
    {0x6F9039, 0x6F903E}, {0x6F9AF4, 0x6F9AFA}, {0x6F9B7E, 0x6F9B83}, {0x6F9BAE, 0x6F9BB8},
    {0x6F9C67, 0x6F9C6C}, {0x6F9CE9, 0x6F9CF3}, {0x6F9D13, 0x6F9D1A},
    {0x70CD10, 0x70D0D0}, {0x73B4A0, 0x73C144},
    {0x6A6EB1, 0x6A6EB7}, {0x6A75B9, 0x6A75BF}, {0x6A7619, 0x6A761F}
};

template<class T>
T FileRecord(const std::vector<char> &file, std::size_t offset) {
    Require(offset <= file.size() && sizeof(T) <= file.size() - offset, "truncated retail PE");
    T value;
    std::memcpy(&value, file.data() + offset, sizeof(T));
    return value;
}

bool RetailBytes(const fs::path &path) {
    if (!fs::exists(path)) {
        std::puts("Retail image absent, skipped on-disk signatures");
        return false;
    }
    std::ifstream in(path, std::ios::binary);
    std::vector<char> file{std::istreambuf_iterator<char>(in), {}};
    auto dos = FileRecord<IMAGE_DOS_HEADER>(file, 0);
    Require(dos.e_magic == IMAGE_DOS_SIGNATURE && dos.e_lfanew > 0, "invalid DOS header");
    auto pe = FileRecord<IMAGE_NT_HEADERS32>(file, dos.e_lfanew);
    Require(pe.Signature == IMAGE_NT_SIGNATURE && pe.FileHeader.Machine == IMAGE_FILE_MACHINE_I386
            && pe.FileHeader.TimeDateStamp == 0x3BDF544E && pe.OptionalHeader.ImageBase == 0x400000,
            "unexpected retail PE");
    std::size_t table = dos.e_lfanew + offsetof(IMAGE_NT_HEADERS32, OptionalHeader) + pe.FileHeader.SizeOfOptionalHeader;
    for (unsigned n = 0; n < pe.FileHeader.NumberOfSections; ++n) {
        auto s = FileRecord<IMAGE_SECTION_HEADER>(file, table + n * sizeof(IMAGE_SECTION_HEADER));
        if (std::memcmp(s.Name, ".text\0\0\0", 8)) continue;
        for (const auto &sig : signatures) {
            unsigned off = sig.address - pe.OptionalHeader.ImageBase - s.VirtualAddress;
            Require(off < s.Misc.VirtualSize && sig.size <= s.Misc.VirtualSize - off && off < s.SizeOfRawData
                    && sig.size <= s.SizeOfRawData - off, "hook outside retail .text");
            auto pos = static_cast<std::uint64_t>(s.PointerToRawData) + off;
            Require(pos + sig.size <= file.size() && !std::memcmp(file.data() + pos, sig.bytes.data(), sig.size),
                    "retail hook instructions differ");
        }
        Require(s.Misc.VirtualSize <= s.SizeOfRawData && s.PointerToRawData < file.size()
                && s.Misc.VirtualSize <= file.size() - s.PointerToRawData, "truncated retail code");
        std::uint32_t hash = 2166136261u;
        for (unsigned i = 0; i < s.Misc.VirtualSize; ++i)
            hash = (hash ^ static_cast<unsigned char>(file[s.PointerToRawData + i])) * 16777619u;
        return hash == 0x42056010 || hash == 0x177F7D86;
    }
    throw std::runtime_error("retail .text missing");
}

// Exercise the retail scorer's early exits with small, resource-free virtual methods.
struct alignas(4) MockRetailTechno {
    std::array<std::uintptr_t, 0x400 / 4> words{};
    std::array<unsigned char, 0xD30> static inline type{};
    static inline void *weapon = nullptr;
    static inline int scored = 0;
    static int __fastcall BuildingType() { return 6; }
    static void *__fastcall Type() { return type.data(); }
    static bool __fastcall Renovator() { ++scored; return false; }
    static int __fastcall SelectWeapon(void *, void *, void *) { return 0; }
    static void *__fastcall WeaponSlot(void *, void *, int) { return &weapon; }
};

void RetailBenchmark(const fs::path &path) {
    auto image = LoadLibraryExW(path.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    Require(image != nullptr, "could not map the retail benchmark image");
    auto base = reinterpret_cast<std::uintptr_t>(image);
    auto inspect = [&](unsigned changed) {
        auto bytes = reinterpret_cast<const unsigned char *>(image);
        return InspectRetail(true, true, [&](unsigned begin, unsigned end, unsigned hash) {
            for (unsigned i = begin; i < end; ++i)
                hash = (hash ^ (bytes[i - 0x400000] ^ (i == changed))) * 16777619u;
            return hash;
        }, [&](unsigned va) { return *reinterpret_cast<const unsigned *>(bytes + (va - 0x400000)); });
    };
    auto original_paths = inspect(0), scorer_patch = inspect(0x6F7D3D), layer_patch = inspect(0x6F9D13);
    Require(original_paths.stable && original_paths.whole_loop && original_paths.sidebar, "retail paths disabled");
    Require(!scorer_patch.stable && scorer_patch.whole_loop && scorer_patch.sidebar, "patched scorer bypassed");
    Require(!layer_patch.whole_loop && layer_patch.targeting && layer_patch.sidebar, "patched layer bypassed");
    using Unit = MockRetailTechno;
    using IsAlly = bool (__thiscall *)(const void *, Unit *);
    using Damage = int (__thiscall *)(Unit *, int);
    using Evaluate = bool (__thiscall *)(Unit *, int, int, int, Unit *, int &, int, const int *);
    std::array<std::uintptr_t, 256> methods{};
    methods[0x2C / 4] = reinterpret_cast<std::uintptr_t>(&Unit::BuildingType);
    methods[0x3C / 4] = base + (0x6F9DC0 - 0x400000);
    methods[0x84 / 4] = reinterpret_cast<std::uintptr_t>(&Unit::Type);
    methods[0x330 / 4] = reinterpret_cast<std::uintptr_t>(&Unit::Renovator);
    methods[0x2E4 / 4] = reinterpret_cast<std::uintptr_t>(&Unit::SelectWeapon);
    methods[0x3F8 / 4] = reinterpret_cast<std::uintptr_t>(&Unit::WeaponSlot);
    std::array<std::array<unsigned, 0x5790 / 4>, 2> houses{};
    houses[1][0x30 / 4] = 1;
    constexpr int count = 4096, rounds = 80;
    std::vector<Unit> units(count);
    std::vector<Unit *> objects(count);
    for (int i = 0; i < count; ++i) {
        auto &words = units[i].words;
        words[0] = reinterpret_cast<std::uintptr_t>(methods.data());
        words[0x21C / 4] = reinterpret_cast<std::uintptr_t>(houses[i % 2].data());
        words[0x94 / 4] = 2;
        words[0x9C / 4] = (i % 256) * 256;
        words[0xA0 / 4] = (i / 256) * 256;
        words[0x6C / 4] = i % 31 == 0;
        objects[i] = &units[i];
    }
    const int coord[3]{};
    constexpr int method = 0x18200, mask = 1 << 6;
    auto ally = reinterpret_cast<IsAlly>(base + (0x4F9A90 - 0x400000));
    auto damage = reinterpret_cast<Damage>(base + (0x6F3970 - 0x400000));
    struct RetailScan {
        std::vector<Unit *> &objects;
        const int *coord;
        Evaluate evaluate;
        Damage damage;
        int Count() const { return static_cast<int>(objects.size()); }
        Unit *ObjectAt(int i) const { return objects[i]; }
        GroundCandidate Describe(Unit *u) const {
            auto &w = u->words;
            auto h = reinterpret_cast<int *>(w[0x21C / 4]);
            return {h[0x30 / 4], static_cast<int>(w[0x9C / 4]), static_cast<int>(w[0xA0 / 4]),
                    w[0x94 / 4] == 2, reinterpret_cast<const unsigned char *>(u)[0x81] != 0, !w[0x6C / 4]};
        }
        std::optional<GroundRelations> Relations() const { return GroundRelations::For(0, 0, false, false, 1); }
        bool AllowsFriendly() const { return damage(objects.front(), -1) < 0; }
        void Score(Unit *u) {
            int value = 0;
            Require(!evaluate(objects.front(), method, mask, -1, u, value, -1, coord),
                    "retail accepted an off-playfield unit");
        }
    } scan{objects, coord, reinterpret_cast<Evaluate>(base + (0x6F7CA0 - 0x400000)), damage};
    auto measure = [](auto run) {
        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < rounds; ++i) run();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };
    Unit::scored = 0;
    auto original = measure([&] {
        for (auto u : objects) {
            if ((!ally(houses[0].data(), u) || scan.AllowsFriendly()) && u->words[0x94 / 4] == 2)
                scan.Score(u);
        }
    });
    auto original_calls = Unit::scored;
    GroundIndex index;
    Unit::scored = 0;
    MTRuntime::Configure(4, true, false);
    auto parallel = [](int n, auto work) {
        MTRuntime::Parallel_For(n, 256, [&](int b, int e, int) { work(b, e); });
    };
    auto filtered = measure([&] {
        Require(ScanGround(index, scan, true, true, parallel) == count, "retail benchmark scan incomplete");
    });
    Require(original_calls == rounds * count / 2 && Unit::scored == rounds * 66, "retail scorer count mismatch");
    std::printf("Retail predicates and scorer vs indexed ground scan: %d scans x %d units, %d -> %d real scorer calls, "
                "%.2f -> %.2f ms (4 workers, synthetic objects)\n", rounds, count, original_calls, Unit::scored,
                original, filtered);
    Unit::scored = 0;
    auto mutable_time = measure([&] {
        Require(ScanGround(index, scan, false, false, parallel) == count, "mutable benchmark scan incomplete");
    });
    MTRuntime::Shutdown();
    Require(Unit::scored == original_calls, "mutable path elided a retail scorer invocation");
    std::printf("Mutable-scorer mode on same CPU fixture: %d calls in %.2f ms\n", Unit::scored, mutable_time);
    FreeLibrary(image);
}

void Module(const fs::path &dll, const fs::path &retail) {
    FixtureDirectory fixture;
    HMODULE handle = LoadLibraryW(dll.c_str());
    Require(handle != nullptr, "LoadLibraryW failed");
    const auto base = reinterpret_cast<const unsigned char *>(handle);
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS32 *>(base + dos->e_lfanew);
    Require(dos->e_magic == IMAGE_DOS_SIGNATURE && nt->Signature == IMAGE_NT_SIGNATURE
            && nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386 && nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC,
            "invalid plugin PE32");
    auto string_is = [&](const char *p, const char *expected) {
        auto off = reinterpret_cast<std::uintptr_t>(p) - reinterpret_cast<std::uintptr_t>(base);
        auto len = std::strlen(expected) + 1;
        return off < nt->OptionalHeader.SizeOfImage && len <= nt->OptionalHeader.SizeOfImage - off
            && !std::memcmp(p, expected, len);
    };
    unsigned found = 0, hosts = 0;
    auto sections = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const auto &s = sections[i];
        bool hooks = !std::memcmp(s.Name, ".syhks00", 8);
        if (!hooks && std::memcmp(s.Name, ".syexe00", 8)) continue;
        Require(s.Misc.VirtualSize && !(s.VirtualAddress % 16) && !(s.Misc.VirtualSize % 16)
                && s.VirtualAddress < nt->OptionalHeader.SizeOfImage
                && s.Misc.VirtualSize <= nt->OptionalHeader.SizeOfImage - s.VirtualAddress, "bad section extent");
        for (unsigned j = 0; j < s.Misc.VirtualSize; j += 16) {
            auto record = base + s.VirtualAddress + j;
            if (hooks) {
                auto &h = *reinterpret_cast<const SyringeHook *>(record);
                auto sig = std::find_if(std::begin(signatures), std::end(signatures),
                                        [&](const auto &v) { return v.address == h.hook_addr; });
                Require(sig != std::end(signatures) && sig->size == h.hook_size && h.hook_size >= 5
                        && string_is(h.hook_name, sig->name), "unknown hook descriptor");
                auto entry = GetProcAddress(handle, sig->name);
                Require(entry != nullptr, "hook export missing");
                SyringeRegisters regs{};
                regs.origin = sig->address;
                Require(reinterpret_cast<unsigned (__cdecl *)(SyringeRegisters *)>(entry)(&regs) == 0,
                        "hook touched non-game process");
                unsigned bit = 1u << (sig - signatures);
                Require(!(found & bit), "duplicate hook");
                found |= bit;
                for (auto v : protected_sites)
                    Require(h.hook_addr >= v.end || h.hook_addr + h.hook_size <= v.begin, "hook collision");
            } else {
                auto &host = *reinterpret_cast<const SyringeHost *>(record);
                Require(host.host_checksum == 0x098465B3 && string_is(host.host_name, "gamemd"), "bad host descriptor");
                ++hosts;
            }
        }
    }
    Require(found == 3 && hosts == 1, "missing Syringe sections or descriptors");
    for (auto name : {"ESPModification", "ZFPreservation", "ReladdrInstructionFixup"}) {
        auto flag = reinterpret_cast<const bool *>(GetProcAddress(handle, name));
        Require(flag && !*flag, "loader feature flag missing or preset");
    }
    auto handshake = reinterpret_cast<HRESULT (__cdecl *)(SyringeHandshakeInfo *)>(GetProcAddress(handle, "SyringeHandshake"));
    Require(handshake && handshake(nullptr) == E_INVALIDARG, "invalid handshake ABI");
    char message[3] = {'?', '?', '!'};
    SyringeHandshakeInfo info{};
    Require(handshake(&info) == E_INVALIDARG, "short handshake accepted");
    info.cbSize = sizeof(info);
    info.exeTimestamp = 0x3BDF544E;
    info.Message = message;
    info.cchMessage = 2;
    for (unsigned size : {4813072u, 4816864u, 5286208u}) {
        info.exeFilesize = size;
        Require(handshake(&info) == S_OK && !message[1] && message[2] == '!', "retail handshake or buffer mismatch");
    }
    info.exeFilesize = 123;
    Require(handshake(&info) != S_OK, "unknown size accepted");
    info.exeTimestamp = 0;
    info.exeFilesize = 4813072;
    Require(handshake(&info) != S_OK, "unknown timestamp accepted");
    auto ini = [](const wchar_t *path, const wchar_t *value) {
        Require(WritePrivateProfileStringW(L"MultiThreading", L"AllowUnknownHost", value, path) != FALSE, "INI write failed");
    };
    ini(L".\\RA2MO.INI", L"true");
    Require(handshake(&info) == S_OK, "MO override missing");
    Require(WritePrivateProfileStringW(L"MultiThreading", L"WorkerThreads", L"4", L".\\RA2MD.INI") != FALSE
            && handshake(&info) == S_OK, "missing MD key hid MO override");
    ini(L".\\RA2MD.INI", L"false");
    Require(handshake(&info) != S_OK, "MD did not take precedence");
    ini(L".\\RA2MD.INI", L"true");
    Require(handshake(&info) == S_OK, "MD override missing");
    Require(FreeLibrary(handle) != FALSE, "DLL unload failed");
    if (RetailBytes(retail)) RetailBenchmark(retail);
}
#endif
}

int __cdecl wmain(int argc, wchar_t **argv) {
    try {
        Targeting();
        Presentation();
#ifdef _M_IX86
        if (argc == 3) Module(fs::absolute(argv[1]), fs::absolute(argv[2]));
        else Require(argc == 1, "expected DLL and retail image paths");
#endif
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
