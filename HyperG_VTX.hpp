#pragma once

#include "HyperG_Vmm.hpp"
#include "HyperG_X86Structs.hpp"
#include <ntdef.h>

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
}GUEST_GP_REGISTER_CONTEXT, *PGUEST_GP_REGISTER_CONTEXT;

typedef struct _GUEST_CONTEXT
{
	PGUEST_GP_REGISTER_CONTEXT GpRegisters;
	RFLAGS Rflags;
} GUEST_CONTEXT, *PGUEST_CONTEXT;

enum class HypercallNumber : unsigned __int32 {
	MinimumHypercallNumber,
	TerminateVmm = MinimumHypercallNumber,   //!< Terminates VMM
	PingVmm,                                 //!< Sends ping to the VMM
	GetSharedProcessorData,                  //!< Returns shared processor data
	MaximumHypercallNumber = GetSharedProcessorData,
};

VOID
InitVCPU(PVCPU Vcpu);

NTSTATUS
StartVm(PVOID Context);

NTSTATUS 
StopVm(PVOID Context);

VOID
VmInit(usize GuestRip, usize GuestRsp);

extern "C"
bool VmExitHandler(PVOID InitialRsp);