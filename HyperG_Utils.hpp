#pragma once

#include <ntddk.h>
#include <intrin.h>
#include "HyperG_Types.hpp"

extern PBOOLEAN KdDebuggerNotPresent;
extern PBOOLEAN KdDebuggerEnabled;
#define KD_DEBUGGER_ENABLED     *KdDebuggerEnabled
#define KD_DEBUGGER_NOT_PRESENT *KdDebuggerNotPresent

#define BREAK() KD_DEBUGGER_ENABLED ? __debugbreak() : __nop()

_IRQL_requires_min_(PASSIVE_LEVEL)
_IRQL_requires_max_(APC_LEVEL)
NTSTATUS
UtilForEachProcessor(NTSTATUS(*CallBackRoutine)(PVOID), PVOID Context);

u64
UtilVirtualToPhysical(void* VirtualAddress);

PVOID
UtilPhysicalToVirtual(u64 PhysicalAddress);

constexpr unsigned long long operator""_KB(unsigned long long v) { return v << 10; }
constexpr unsigned long long operator""_MB(unsigned long long v) { return v << 20; }
constexpr unsigned long long operator""_GB(unsigned long long v) { return v << 30; }

static_assert(4_KB == 4096ULL, "KB");
static_assert(2_MB == 0x200000ULL, "MB");
static_assert(1_GB == 0x40000000ULL, "GB");