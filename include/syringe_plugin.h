// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>

struct SyringeRegisters {
    std::uint32_t origin, flags, EDI, ESI, EBP, ESP, EBX, EDX, ECX, EAX;
};

struct SyringeHandshakeInfo {
    std::int32_t cbSize, num_hooks;
    std::uint32_t checksum, exeFilesize, exeTimestamp, exeCRC;
    std::int32_t cchMessage;
    char *Message;
};

struct alignas(16) SyringeHook {
    std::uint32_t hook_addr, hook_size;
    const char *hook_name;
};

struct alignas(16) SyringeHost {
    std::uint32_t host_checksum;
    const char *host_name;
};

#ifdef RA2ModernMT_EXPORTS
#define RA2_SYRINGE_EXPORT __declspec(dllexport)
#else
#define RA2_SYRINGE_EXPORT
#endif

extern "C" RA2_SYRINGE_EXPORT long __cdecl SyringeHandshake(SyringeHandshakeInfo *);

namespace SyringeFeatures {
extern "C" {
    extern RA2_SYRINGE_EXPORT bool ESPModification;
    extern RA2_SYRINGE_EXPORT bool ZFPreservation;
    extern RA2_SYRINGE_EXPORT bool ReladdrInstructionFixup;
}
}
#undef RA2_SYRINGE_EXPORT

static_assert(sizeof(SyringeRegisters) == 40 && offsetof(SyringeRegisters, ESP) == 20);
static_assert(sizeof(SyringeHook) == 16 && sizeof(SyringeHost) == 16);
#ifdef _M_IX86
static_assert(sizeof(SyringeHandshakeInfo) == 32 && offsetof(SyringeHandshakeInfo, Message) == 28);
static_assert(offsetof(SyringeHook, hook_name) == 8 && offsetof(SyringeHost, host_name) == 4);
#endif

namespace ra2mt {

inline constexpr std::uint32_t ground_hook = 0x006F9C7A;
inline constexpr std::uint32_t sidebar_hook = 0x006A73B1;

// Resume at TEST AL,AL with the register values produced by the retail owner lookup.
inline void OwnerResult(SyringeRegisters &r, std::uint32_t items, std::uint32_t object,
                        std::uint32_t house, std::uint32_t owner, int house_id, int owner_id, unsigned allies) {
    r.EDI = object;
    r.EDX = items;
    r.ECX = object;
    r.EAX = owner;
    bool allied = true;
    if (owner != house) {
        r.EAX = owner_id;
        r.ECX = house_id;
        if (house_id != owner_id) {
            allied = false;
            if (owner_id != -1) {
                r.ECX = owner_id;
                r.EDX = 1u << (static_cast<unsigned>(owner_id) & 31);
                r.EAX = allies;
                allied = (allies & r.EDX) != 0;
            }
        }
    }
    r.EAX = (r.EAX & ~0xFFu) | static_cast<unsigned>(allied);
}

struct RetailPaths {
    bool targeting = false, whole_loop = false, stable = false, sidebar = false;
};

template<class Hash, class Word>
RetailPaths InspectRetail(bool target, bool present, Hash hash, Word word) {
    auto span = [&](unsigned begin, unsigned end) { return hash(begin, end, 2166136261u); };
    RetailPaths p;
    p.targeting = target && span(ground_hook + 6, 0x6F9C97) == 0x82A8E039
        && span(0x4F9A50, 0x4F9AE0) == 0xF4E3BE9C && span(0x6F9DC0, 0x6F9DC7) == 0x45E101CC;
    p.whole_loop = p.targeting && span(ground_hook + 6, 0x6F9DA1) == 0x3964124D
        && span(0x6F3970, 0x6F3AC1) == 0x8A949771;
    if (p.whole_loop) {
        // Only the two installed dispatch sites may differ from a verified text image.
        auto text = span(0x401000, sidebar_hook);
        text = hash(sidebar_hook + 6, ground_hook, text);
        text = hash(ground_hook + 6, 0x7E038D, text);
        p.stable = (text == 0x730B11D9 || text == 0x74454973) && span(0x7E1608, 0x811074) == 0x23795907;
    }
    p.sidebar = present && span(sidebar_hook + 6, 0x6A7488) == 0x58E63BA8
        && span(0x4BB080, 0x4BB0CB) == 0x05DAA5A6 && span(0x4BB0D0, 0x4BB5E7) == 0x8A5607CC
        && span(0x411510, 0x411534) == 0x029323A7
        && word(0x7E85D4 + 8) == 0x4BB080 && word(0x7E85D4 + 0xC) == 0x4BB0D0
        && word(0x7E85D4 + 0x78) == 0x411510;
    return p;
}

struct GroundCandidate {
    int owner;
    int x, y;
    bool ground, limbo, zero_strength;
};

struct GroundRelations {
    std::uint32_t allied, permitted;

    static GroundRelations For(int house, std::uint32_t allies, bool allies_only, bool enemy_only, int enemy) {
        allies |= 1u << house;
        std::uint32_t owners = allies_only ? allies : UINT32_MAX;
        if (enemy_only) owners &= static_cast<unsigned>(enemy) < 32 ? 1u << enemy : 0u;
        return {allies, owners};
    }
};

// Sector lists build an index mask. Scoring visits its set bits in original vector order.
class GroundIndex {
    static constexpr int axis = 64;
    static constexpr int outside = axis * axis;
    struct Sector {
        int head = -1;
        std::uint32_t owners = 0;
    };
    std::array<Sector, outside + 1> sectors{};
    std::vector<int> occupied, next;
    std::vector<std::uint16_t> sector;
    std::vector<std::uint32_t> owner;
    std::vector<std::uint64_t> accepted;
    std::uint32_t accepted_owners = 0;
    bool ready = false;

public:
    template<class Read, class Parallel>
    bool Build(int count, std::uint32_t owners, bool early_health, Read read, Parallel parallel) {
        bool rebuild = !ready || owner.size() != static_cast<std::size_t>(count);
        ready = false;
        sector.resize(count);
        owner.resize(count);
        next.resize(count);
        std::atomic<bool> modified{false}, invalid{false};
        parallel(count, [&](int begin, int end) {
            bool changed = false;
            for (int i = begin; i < end; ++i) {
                GroundCandidate c = read(i);
                if (static_cast<unsigned>(c.owner) >= 32) {
                    invalid.store(true, std::memory_order_relaxed);
                    break;
                }
                unsigned key = outside;
                std::uint32_t house = 0;
                if (c.ground && (!early_health || (!c.limbo && !c.zero_strength))) {
                    unsigned x = static_cast<unsigned>(c.x) / (8 * 256);
                    unsigned y = static_cast<unsigned>(c.y) / (8 * 256);
                    if (x < axis && y < axis) key = y * axis + x;
                    house = 1u << c.owner;
                }
                if (owner[i] != house || sector[i] != key) {
                    owner[i] = house;
                    sector[i] = static_cast<std::uint16_t>(key);
                    changed = true;
                }
            }
            if (changed) modified.store(true, std::memory_order_relaxed);
        });
        if (invalid.load(std::memory_order_relaxed)) return false;
        if (rebuild || modified.load(std::memory_order_relaxed)) {
            for (int key : occupied) sectors[key] = {};
            occupied.clear();
            for (int i = 0; i < count; ++i) {
                if (!owner[i]) continue;
                auto &bucket = sectors[sector[i]];
                if (bucket.head == -1) occupied.push_back(sector[i]);
                next[i] = bucket.head;
                bucket.head = i;
                bucket.owners |= owner[i];
            }
        } else if (accepted_owners == owners) {
            ready = true;
            return true;
        }
        accepted.assign((static_cast<std::size_t>(count) + 63) / 64, 0);
        for (int key : occupied) {
            auto &bucket = sectors[key];
            if (!(bucket.owners & owners)) continue;
            for (int i = bucket.head; i != -1; i = next[i]) {
                if (owner[i] & owners) accepted[i / 64] |= UINT64_C(1) << (i % 64);
            }
        }
        accepted_owners = owners;
        ready = true;
        return true;
    }

    template<class Visit>
    int VisitOrdered(Visit visit) const {
        for (std::size_t word = 0; word < accepted.size(); ++word) {
            for (auto bits = accepted[word]; bits; bits &= bits - 1) {
                int i = static_cast<int>(word * 64 + std::countr_zero(bits));
                if (!visit(i)) return i + 1;
            }
        }
        return static_cast<int>(owner.size());
    }
};

template<class Object>
struct BestTarget {
    Object object;
    int score;

    template<class Evaluate>
    void Consider(Object candidate, Evaluate evaluate) {
        int value = 0;
        if (evaluate(candidate, value) && value > score) {
            object = candidate;
            score = value;
        }
    }
};

template<class Scan, class Parallel>
int ScanGround(GroundIndex &index, Scan &scan, bool early_health, bool stable, Parallel parallel) {
    auto relations = scan.Relations();
    if (!relations) return -1;
    auto owners = relations->permitted;
    if ((owners & relations->allied) && !scan.AllowsFriendly()) owners &= ~relations->allied;
    int next = -1;
    if (!stable) {
        // A near callback invalidates the rest of a speculative snapshot.
        int count = scan.Count();
        for (int i = 0; i < count && i < 64; ++i) {
            auto object = scan.ObjectAt(i);
            auto c = scan.Describe(object);
            if (static_cast<unsigned>(c.owner) >= 32) return -1;
            if (c.ground && (!early_health || (!c.limbo && !c.zero_strength)) && (owners & (1u << c.owner))) {
                scan.Score(object);
                next = i + 1;
                break;
            }
        }
    }
    if (next < 0) {
        try {
            if (!index.Build(scan.Count(), owners, early_health, [&](int i) { return scan.Describe(scan.ObjectAt(i)); },
                             parallel)) return -1;
        } catch (...) {
            return -1;
        }
        next = index.VisitOrdered([&](int i) {
            scan.Score(scan.ObjectAt(i));
            return stable;
        });
    }
    // Re-read the vector and eligibility after a callback that can change the world.
    if (!stable) {
        relations.reset();
        std::optional<bool> allow_friendly;
        for (; next < scan.Count(); ++next) {
            auto object = scan.ObjectAt(next);
            auto candidate = scan.Describe(object);
            if (static_cast<unsigned>(candidate.owner) >= 32) break;
            if (!candidate.ground || (early_health && (candidate.limbo || candidate.zero_strength))) continue;
            if (!relations) relations = scan.Relations();
            if (!relations) break;
            auto bit = 1u << candidate.owner;
            if (!(relations->permitted & bit)) continue;
            if (relations->allied & bit) {
                if (!allow_friendly.has_value()) allow_friendly = scan.AllowsFriendly();
                if (!*allow_friendly) continue;
            }
            scan.Score(object);
            relations.reset();
            allow_friendly.reset();
        }
    }
    return next;
}

struct Pixels16 {
    const unsigned char *data;
    unsigned width, height, pitch;

    bool Valid() const {
        return data && width && height && width <= pitch / 2 && height <= PTRDIFF_MAX / pitch;
    }
};

inline bool SidebarAlreadyVisible(Pixels16 src, Pixels16 dst, unsigned x, unsigned y) {
    if (!src.Valid() || !dst.Valid() || x > dst.width || y > dst.height
        || src.width > dst.width - x || src.height > dst.height - y) return false;
    for (unsigned row = 0; row < src.height; ++row) {
        if (std::memcmp(src.data + std::size_t(row) * src.pitch,
                        dst.data + std::size_t(row + y) * dst.pitch + x * 2,
                        src.width * 2) != 0) return false;
    }
    return true;
}

}
