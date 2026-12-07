#pragma once

#include <ntddk.h>
#include <intrin.h>

extern PBOOLEAN KdDebuggerNotPresent;
extern PBOOLEAN KdDebuggerEnabled;
#define KD_DEBUGGER_ENABLED     *KdDebuggerEnabled
#define KD_DEBUGGER_NOT_PRESENT *KdDebuggerNotPresent

#define BREAK() KD_DEBUGGER_ENABLED ? __debugbreak() : __nop()

_IRQL_requires_min_(PASSIVE_LEVEL)
_IRQL_requires_max_(APC_LEVEL)
NTSTATUS
UtilForEachProcessor(NTSTATUS(*CallBackRoutine)(PVOID), PVOID Context);