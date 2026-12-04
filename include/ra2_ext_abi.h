// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef RA2_EXT_ABI_H
#define RA2_EXT_ABI_H

#include <stdint.h>

#if defined(_MSC_VER)
#define RA2_EXT_CALL __cdecl
#else
#define RA2_EXT_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum { RA2_EXT_ABI_VERSION = 1, RA2_EXT_MAX_HOUSES = 128, RA2_EXT_REGISTERS = 16 };
// Handles encode a nonzero 32-bit creation serial, an 8-bit kind and a 24-bit slot.
typedef uint64_t RA2ExtHandle;
typedef uint64_t RA2ExtContext;

typedef uint32_t RA2ExtEntityKind;
enum {
    RA2_EXT_INVALID, RA2_EXT_HOUSE, RA2_EXT_UNIT, RA2_EXT_INFANTRY,
    RA2_EXT_BUILDING, RA2_EXT_AIRCRAFT, RA2_EXT_BULLET, RA2_EXT_CELL
};

typedef int32_t RA2ExtResult;
enum {
    RA2_EXT_OK, RA2_EXT_ERR_STALE_HANDLE, RA2_EXT_ERR_PERMISSION_DENIED,
    RA2_EXT_ERR_OUT_OF_FUEL, RA2_EXT_ERR_INVALID_ARGUMENT, RA2_EXT_ERR_INVALID_PROPERTY,
    RA2_EXT_ERR_INVALID_INSTRUCTION, RA2_EXT_ERR_DIVIDE_BY_ZERO, RA2_EXT_ERR_BAD_JUMP,
    RA2_EXT_ERR_CALLBACK
};

typedef uint32_t RA2ExtAuthority;
// Client callbacks may read game state. Only simulation callbacks may stage writes or draw random numbers.
enum { RA2_EXT_SIM, RA2_EXT_CLIENT_READ_ONLY };

typedef uint32_t RA2ExtProperty;
// Simulation modules can write positive strength and nonnegative credits. Other properties are read-only.
enum {
    RA2_EXT_PROP_STRENGTH, RA2_EXT_PROP_MAX_STRENGTH, RA2_EXT_PROP_COORD_X,
    RA2_EXT_PROP_COORD_Y, RA2_EXT_PROP_COORD_Z, RA2_EXT_PROP_HOUSE_CREDITS,
    RA2_EXT_PROP_MISSION, RA2_EXT_PROP_OWNER_HANDLE
};

typedef uint32_t RA2ExtEventKind;
enum { RA2_EXT_ON_SCENARIO_START, RA2_EXT_ON_TICK, RA2_EXT_ON_DAMAGE, RA2_EXT_ON_DESTROY };
#define RA2_EXT_EVENT_MASK(kind) (UINT32_C(1) << (kind))

typedef struct RA2ExtEvent {
    RA2ExtEventKind kind;
    uint32_t reserved;
    uint64_t tick;
    RA2ExtHandle subject;
    RA2ExtHandle other;
    int64_t value;
} RA2ExtEvent;

enum {
    RA2_EXT_LOAD_IMM, RA2_EXT_ADD, RA2_EXT_SUB, RA2_EXT_MUL, RA2_EXT_DIV_SAFE,
    RA2_EXT_CMP_LT, RA2_EXT_CMP_EQ, RA2_EXT_JMP, RA2_EXT_JZ, RA2_EXT_CALL_HOST, RA2_EXT_RET
};
enum {
    RA2_EXT_GET_PROP, RA2_EXT_SET_PROP, RA2_EXT_IS_ALLY, RA2_EXT_SET_ALLY, RA2_EXT_RANDOM_RANGED
};

// R0..3 start with subject, other, value and tick. Arithmetic writes Ra from Rb and Rc.
// Branch offsets are relative to the next instruction. JZ tests Ra.
typedef struct RA2ExtInstruction {
    uint8_t op, a, b, c;
    uint32_t reserved;
    int64_t imm;
} RA2ExtInstruction;

// CALL_HOST selects a service with imm, reads consecutive arguments from Rb, and writes Ra.
// Argument order matches the functions below, excluding the invocation context and output.
typedef struct RA2ExtAPI {
    uint32_t abi_version;
    uint32_t struct_size;
    RA2ExtResult (RA2_EXT_CALL *get_prop)(RA2ExtContext, RA2ExtHandle, RA2ExtProperty, int64_t *);
    RA2ExtResult (RA2_EXT_CALL *set_prop)(RA2ExtContext, RA2ExtHandle, RA2ExtProperty, int64_t);
    RA2ExtResult (RA2_EXT_CALL *is_ally)(RA2ExtContext, RA2ExtHandle, RA2ExtHandle, uint32_t *);
    RA2ExtResult (RA2_EXT_CALL *set_ally)(RA2ExtContext, RA2ExtHandle, RA2ExtHandle, uint32_t);
    RA2ExtResult (RA2_EXT_CALL *random_ranged)(RA2ExtContext, int32_t, int32_t, int32_t *);
    // A cooperative computation checkpoint costs one API call plus the requested units.
    RA2ExtResult (RA2_EXT_CALL *consume_fuel)(RA2ExtContext, uint32_t units);
} RA2ExtAPI;

// Trusted native callbacks run synchronously. The context is valid only during that callback.
// Callback entry and each API call cost one unit. A failure discards staged writes and random draws.
typedef RA2ExtResult (RA2_EXT_CALL *RA2ExtCallback)(const RA2ExtAPI *, RA2ExtContext, const RA2ExtEvent *);
typedef struct RA2ExtModuleDesc {
    uint32_t abi_version;
    uint32_t struct_size;
    RA2ExtAuthority authority;
    uint32_t event_mask;
    RA2ExtCallback callback;
} RA2ExtModuleDesc;

float RA2_EXT_CALL RA2Ext_Canonicalize_F32(float value);
double RA2_EXT_CALL RA2Ext_Canonicalize_F64(double value);

#ifdef __cplusplus
}
#endif
#endif
