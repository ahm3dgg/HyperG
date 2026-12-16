#pragma once

#include "IA32.hpp"
#include <ntddk.h>

typedef struct _GUEST_GP_REGISTER_CONTEXT
{
	u64 R15;
	u64 R14;
	u64 R13;
	u64 R12;
	u64 R11;
	u64 R10;
	u64 R9;
	u64 R8;
	u64 Rdi;
	u64 Rsi;
	u64 Rbp;
	u64 Rsp;
	u64 Rbx;
	u64 Rdx;
	u64 Rcx;
	u64 Rax;
} GUEST_GP_REGISTER_CONTEXT, * PGUEST_GP_REGISTER_CONTEXT;

typedef struct _GUEST_CONTEXT
{
	PGUEST_GP_REGISTER_CONTEXT GpRegisters;
	RFLAGS Rflags;
	u64 Rip;
} GUEST_CONTEXT, * PGUEST_CONTEXT;

typedef struct _ADDRESS
{
	usize Physical;
	usize Virtual;
} ADDRESS, * PADDRESS;

typedef struct _VCPU
{
	ADDRESS Vmxon;
	ADDRESS Vmcs;
	PEPT_EPML4E pml4;
	struct _HOOKED_FUNCTION_ENTRY* SteppedHook;
} VCPU, * PVCPU;

extern u64 gSystemCr3;

enum class HypercallNumber : u32
{
	StopVmm = 0
};

NTSTATUS
VmStart(PVOID Context);

NTSTATUS
VmStop(PVOID Context);

extern "C"
bool VmmExitHandler(void* InitialRsp);

void
VmmDisableVmx();

using TVmExitHandler = bool(*)(PVCPU Vcpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip);
using TVmLaunchPreCallback = void(*)(PVCPU VCpu);

void
VmmOverrideVmExitHandler(VmxExitReason VmExitReason, TVmExitHandler Handler);

void
VmmRegisterVmLaunchPreCallback(TVmLaunchPreCallback VmLaunchPreCallback);

void
VmmEnableMTF();

void
VmmDisableMTF();