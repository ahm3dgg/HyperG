#pragma once

#include "HyperG_Types.hpp"
#include "HyperG_X86Structs.hpp"

#define DECLSPEC_ALIGN(x)   __declspec(align(x))

typedef struct _ADDRESS
{
	usize Physical;
	usize Virtual;
}ADDRESS, * PADDRESS;

typedef struct _MTRR
{
	u32 Enabled;
    u32 Type;
    u64 PhysicalAddressMin;
    u64 PhysicalAddressMax;
} MTRR, *PMTRR;

typedef struct _VCPU
{
	ADDRESS Vmxon;
	ADDRESS Vmcs;

	u64 DefaultMemoryType;
	MTRR MtrrData[16];

	PEPT_EPML4E pml4;
}VCPU, * PVCPU;