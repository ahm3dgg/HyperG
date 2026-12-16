#pragma once
#include "IA32.hpp"

typedef struct _MTRR
{
	u32 Enabled;
	u32 Type;
	u64 PhysicalAddressMin;
	u64 PhysicalAddressMax;
} MTRR, * PMTRR;

static PMTRR Mtrrs;
static u64 MtrrCount;

void
MtrrsCollect();

u32
MtrrDefaultMemoryType();

u32
MtrrGetMemoryTypeByAddress(u64 PhysicalAddress);