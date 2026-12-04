// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "syringe_plugin.h"
#include "mt_runtime.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>
#include "always.h"
#include "ini.h"

using namespace ra2mt;
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 4);

// The worker pool's engine-INI overload reads game-owned INI objects through their retail methods.
int INIClass::Get_Int(const char *section, const char *key, int fallback) const {
    using Get = int (__thiscall *)(const INIClass *, const char *, const char *, int);
    return reinterpret_cast<Get>(0x5276D0)(this, section, key, fallback);
}

bool INIClass::Get_Bool(const char *section, const char *key, bool fallback) const {
    using Get = bool (__thiscall *)(const INIClass *, const char *, const char *, bool);
    return reinterpret_cast<Get>(0x5295F0)(this, section, key, fallback);
}

namespace SyringeFeatures {
extern "C" {
    __declspec(dllexport) bool ESPModification = false;
    __declspec(dllexport) bool ZFPreservation = false;
    __declspec(dllexport) bool ReladdrInstructionFixup = false;
}
}

#pragma section(".syhks00", read)
#pragma section(".syexe00", read)
extern "C" {
    extern __declspec(allocate(".syhks00")) const SyringeHook MTGroundAndSidebar[] = {
        {ground_hook, 6, "MTGroundScan"}, {sidebar_hook, 6, "MTSidebarPresent"}
    };
    extern __declspec(allocate(".syexe00")) const SyringeHost MTRetailHost = {0x098465B3, "gamemd"};
}
#pragma comment(linker, "/include:_MTGroundAndSidebar")
#pragma comment(linker, "/include:_MTRetailHost")

namespace {

template<class T>
T Read(Address address, unsigned offset = 0) {
    T result;
    std::memcpy(&result, reinterpret_cast<const void *>(address + offset), sizeof(T));
    return result;
}

template<class Function>
Function Method(Address object, unsigned slot) {
    return Read<Function>(Read<Address>(object), slot);
}

bool Retail(std::uint32_t stamp, std::uint32_t size) {
    return stamp == 0x3BDF544E && (size == 4813072 || size == 4816864 || size == 5286208);
}

struct Settings {
    bool allow_unknown, targeting, present;
    int workers;
};

Settings ReadSettings() {
    constexpr auto section = L"MultiThreading";
    constexpr auto md = L".\\RA2MD.INI", mo = L".\\RA2MO.INI";
    auto flag = [&](const wchar_t *name, bool fallback) {
        wchar_t inherited[32]{}, value[32]{};
        GetPrivateProfileStringW(section, name, L"", inherited, 32, mo);
        GetPrivateProfileStringW(section, name, inherited, value, 32, md);
        if (!_wcsicmp(value, L"true") || !_wcsicmp(value, L"yes") || !wcscmp(value, L"1")) return true;
        if (!_wcsicmp(value, L"false") || !_wcsicmp(value, L"no") || !wcscmp(value, L"0")) return false;
        return fallback;
    };
    return {flag(L"AllowUnknownHost", false), flag(L"EnableSyringeTargeting", true),
            flag(L"EnableSyringeCoalescePresent", true),
            static_cast<int>(GetPrivateProfileIntW(section, L"WorkerThreads",
                GetPrivateProfileIntW(section, L"WorkerThreads", 0, mo), md))};
}

bool CompatibleImage(bool allow_unknown) {
    Address image = reinterpret_cast<Address>(GetModuleHandleW(nullptr));
    if (image != 0x400000) return false;
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(image + Read<IMAGE_DOS_HEADER>(image).e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < 0x710000) return false;
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    WIN32_FILE_ATTRIBUTE_DATA file{};
    return length && length < MAX_PATH && GetFileAttributesExW(path, GetFileExInfoStandard, &file)
        && (allow_unknown || (!file.nFileSizeHigh && Retail(nt->FileHeader.TimeDateStamp, file.nFileSizeLow)));
}

std::uint32_t CodeHash(Address begin, Address end, std::uint32_t hash = 2166136261u) {
    while (begin < end) {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<const void *>(begin), &region, sizeof(region))
            || region.State != MEM_COMMIT || (region.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
        Address limit = reinterpret_cast<Address>(region.BaseAddress) + region.RegionSize;
        if (limit > end) limit = end;
        for (; begin < limit; ++begin) hash = (hash ^ Read<unsigned char>(begin)) * 16777619u;
    }
    return hash;
}

const RetailPaths &Features() {
    static const RetailPaths features = [] {
        auto settings = ReadSettings();
        if (!CompatibleImage(settings.allow_unknown)) return RetailPaths{};
        auto paths = InspectRetail(settings.targeting, settings.present, CodeHash,
                                   [](Address va) { return Read<Address>(va); });
        if (paths.whole_loop) {
            HMODULE pinned{};
            paths.whole_loop = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                reinterpret_cast<LPCWSTR>(&MTGroundAndSidebar), &pinned) != FALSE;
            if (paths.whole_loop) MTRuntime::Configure(settings.workers, true, false);
        }
        return paths;
    }();
    return features;
}

constexpr Address technos = 0xA8EC78;

bool RetailTechnoTable(Address object) {
    auto table = Read<Address>(object);
    return table >= 0x7E1608 && table <= 0x811074 - 0x3FC;
}

GroundCandidate ReadCandidate(Address object) {
    if (!object || !RetailTechnoTable(object) || Method<Address>(object, 0x3C) != 0x6F9DC0) return {-1};
    auto house = Read<Address>(object, 0x21C);
    if (!house) return {-1};
    return {Read<int>(house, 0x30), Read<int>(object, 0x9C), Read<int>(object, 0xA0),
            Read<int>(object, 0x94) == 2, Read<unsigned char>(object, 0x81) != 0, Read<int>(object, 0x6C) == 0};
}

using QueryInt = int (__thiscall *)(Address);
using QueryType = Address (__thiscall *)(Address);
using CombatDamage = int (__thiscall *)(Address, int);
using HumanPlayer = bool (__thiscall *)(Address);
using CanTarget = bool (__thiscall *)(Address, int, int, int, Address, int &, int, Address);

struct GroundScan {
    Address attacker, stack;
    int method, mask, zone;
    Address coord;
    bool controlled, enemy_only;
    BestTarget<Address> best;

    explicit GroundScan(const SyringeRegisters &r)
        : attacker(r.ESI), stack(r.ESP), method(Read<int>(stack, 0x70)), mask(Read<int>(stack, 0x14)),
          zone(Read<int>(stack, 0x3C)), coord(r.EBP),
          controlled(Read<unsigned char>(stack, 0x13) != 0), enemy_only(Read<unsigned char>(stack, 0x78) != 0),
          best{Read<Address>(stack, 0x20), Read<int>(stack, 0x1C)} {}

    static int Count() { return Read<int>(technos, 0x10); }
    static Address ObjectAt(int i) { return Read<const Address *>(technos, 4)[i]; }
    static GroundCandidate Describe(Address object) { return ReadCandidate(object); }

    bool AllowsFriendly() const {
        if (controlled || Read<unsigned char>(attacker, 0x298)) return true;
        auto type = Method<QueryType>(attacker, 0x84)(attacker);
        if (Read<unsigned char>(type, 0x6C0)) return true;
        if (reinterpret_cast<CombatDamage>(0x6F3970)(attacker, -1) < 0) return true;
        return !reinterpret_cast<HumanPlayer>(0x50B730)(Read<Address>(attacker, 0x21C))
            && Method<QueryInt>(attacker, 0x2C)(attacker) == 15
            && Read<unsigned char>(Read<Address>(attacker, 0x6C0), 0xEC3);
    }

    std::optional<GroundRelations> Relations() const {
        auto house = Read<Address>(attacker, 0x21C);
        if (!house) return {};
        int id = Read<int>(house, 0x30);
        if (static_cast<unsigned>(id) >= 32) return {};
        return GroundRelations::For(id, Read<std::uint32_t>(house, 0x5788),
                                   (method & 0x4000) != 0, enemy_only, Read<int>(house, 0x5600));
    }

    void Score(Address object) {
        best.Consider(object, [&](Address candidate, int &value) {
            return reinterpret_cast<CanTarget>(0x6F7CA0)(attacker, method, mask, -1, candidate, value, zone, coord);
        });
    }

    unsigned Resume(SyringeRegisters &r, int index) const {
        std::memcpy(reinterpret_cast<void *>(stack + 0x20), &best.object, sizeof(best.object));
        std::memcpy(reinterpret_cast<void *>(stack + 0x1C), &best.score, sizeof(best.score));
        if (index >= Read<int>(technos, 0x10)) return 0x6F9DA1;
        r.EBX = index;
        r.EBP = coord;
        return 0x6F9C7A;
    }
};

// Resume before the native friendship branch so modified friendly-fire and layer rules still run.
unsigned CheckOwner(SyringeRegisters &r) {
    Address object = GroundScan::ObjectAt(r.EBX);
    if (!object || Method<Address>(object, 0x3C) != 0x6F9DC0) return 0;
    auto house = Read<Address>(r.ESI, 0x21C);
    auto owner = Read<Address>(object, 0x21C);
    if (!house || !owner) return 0;
    OwnerResult(r, Read<Address>(technos, 4), object, house, owner, Read<int>(house, 0x30),
                Read<int>(owner, 0x30), Read<unsigned>(house, 0x5788));
    int zero = 0;
    std::memcpy(reinterpret_cast<void *>(r.ESP + 0x74), &zero, sizeof(zero));
    return 0x6F9C97;
}

bool Describe(Address surface, DDSURFACEDESC &desc, HMODULE wrapper) {
    if (!surface || Read<Address>(surface) != 0x7E85D4) return false;
    auto dd = Read<IDirectDrawSurface *>(surface, 0x1C);
    if (!dd) return false;
    MEMORY_BASIC_INFORMATION region{};
    if (!VirtualQuery(*reinterpret_cast<void **>(dd), &region, sizeof(region))
        || region.AllocationBase != wrapper || dd->IsLost() != DD_OK || dd->GetSurfaceDesc(&desc) != DD_OK) return false;
    return desc.lpSurface && desc.lPitch > 0 && desc.ddpfPixelFormat.dwFlags == DDPF_RGB
        && desc.ddpfPixelFormat.dwRGBBitCount == 16 && !(desc.ddsCaps.dwCaps & (DDSCAPS_FLIP | DDSCAPS_BACKBUFFER))
        && desc.dwWidth == Read<unsigned>(surface, 4) && desc.dwHeight == Read<unsigned>(surface, 8);
}

}

extern "C" __declspec(dllexport) HRESULT __cdecl SyringeHandshake(SyringeHandshakeInfo *info) {
    if (!info || info->cbSize < static_cast<int>(sizeof(*info))) return E_INVALIDARG;
    if (!Retail(info->exeTimestamp, info->exeFilesize) && !ReadSettings().allow_unknown) return S_FALSE;
    if (info->Message && info->cchMessage > 0) {
        lstrcpynA(info->Message, "RA2ModernMT", info->cchMessage);
    }
    return S_OK;
}

extern "C" __declspec(dllexport) unsigned __cdecl MTGroundScan(SyringeRegisters *r) {
    if (!r || r->origin != ground_hook || !Features().targeting) return 0;
    if (!Features().whole_loop || r->EBX != 0 || !RetailTechnoTable(r->ESI)) return CheckOwner(*r);
    int count = Read<int>(technos, 0x10);
    if (count < 64) return 0;
    static thread_local bool busy = false;
    if (busy) return 0;
    busy = true;
    struct Reset { bool &flag; ~Reset() { flag = false; } } reset{busy};
    GroundScan scan(*r);
    const auto &features = Features();
    static thread_local GroundIndex snapshot;
    int next = ScanGround(snapshot, scan, features.stable, features.stable, [](int n, auto work) {
        MTRuntime::Parallel_For(n, 256, [&](int begin, int end, int) { work(begin, end); });
    });
    return next < 0 ? 0 : scan.Resume(*r, next);
}

extern "C" __declspec(dllexport) unsigned __cdecl MTSidebarPresent(SyringeRegisters *r) {
    if (!r || r->origin != sidebar_hook || !Features().sidebar) return 0;
    static HMODULE const wrapper = GetModuleHandleW(L"ddraw.dll");
    static bool const memory_surfaces = wrapper && GetProcAddress(wrapper, "GameHandlesClose")
        && GetProcAddress(wrapper, "pvBmpBits");
    if (!memory_surfaces) return 0;
    if (Read<int>(r->ESP, 0x10) || Read<int>(r->ESP, 0x14)) return 0;
    DDSURFACEDESC src{}, dst{};
    src.dwSize = sizeof(src);
    dst.dwSize = sizeof(dst);
    if (!Describe(Read<Address>(0x887300), src, wrapper) || !Describe(Read<Address>(0x887308), dst, wrapper)
        || !(dst.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE) || (src.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE)
        || std::memcmp(&src.ddpfPixelFormat, &dst.ddpfPixelFormat, sizeof(DDPIXELFORMAT))) return 0;
    auto pixels = [](const DDSURFACEDESC &d) -> Pixels16 {
        return {static_cast<const unsigned char *>(d.lpSurface), d.dwWidth, d.dwHeight, static_cast<unsigned>(d.lPitch)};
    };
    unsigned x = Read<unsigned char>(0xA8EB7C) ? Read<unsigned>(0x886FA8) : 0;
    return SidebarAlreadyVisible(pixels(src), pixels(dst), x, 0) ? 0x6A7481 : 0;
}
