#include "Mtrrs.hpp"
#include "AsmRoutines.hpp"
#include <ntddk.h>
#include <intrin.h>

void MtrrsCollect()
{
	MTRR_CAPABILITIES mtrr_cap = { AsmReadMsr(Msr::Ia32MtrrCap) };

	Mtrrs = (PMTRR)ExAllocatePool(NonPagedPool, sizeof(MTRR) * mtrr_cap.VarCnt);
	MtrrCount = mtrr_cap.VarCnt;

	RtlSecureZeroMemory(Mtrrs, sizeof(MTRR) * mtrr_cap.VarCnt);

	for (u64 i = 0; i < mtrr_cap.VarCnt; i++)
	{
		auto msr_base = static_cast<Msr>((u64)Msr::Ia32MtrrPhysBaseN + i * 2);
		auto msr_mask = static_cast<Msr>((u64)Msr::Ia32MtrrPhysMaskN + i * 2);

		MTRR_VARIABLE_BASE mtrr_base{ AsmReadMsr(msr_base) };
		MTRR_VARIABLE_MASK mtrr_mask{ AsmReadMsr(msr_mask) };

		Mtrrs[i].Type = mtrr_base.Type;
		Mtrrs[i].Enabled = mtrr_mask.Enabled;

		unsigned long bit = 0;
		_BitScanForward64(&bit, mtrr_mask.PhysMask * 4096);

		if (Mtrrs[i].Enabled)
		{
			auto physc_min = mtrr_base.PhysBase * 4096;
			auto physc_max = physc_min + (1ULL << bit) - 1;

			Mtrrs[i].PhysicalAddressMin = physc_min;
			Mtrrs[i].PhysicalAddressMax = physc_max;
		}
	}
}

u32 MtrrDefaultMemoryType()
{
	return static_cast<u32>(AsmReadMsr(Msr::Ia32MtrrDefType));
}

u32 MtrrGetMemoryTypeByAddress(u64 PhysicalAddress)
{
	u32 memory_type = MtrrDefaultMemoryType();

	for (u64 i = 0; i < MtrrCount; i++)
	{
		if (Mtrrs[i].Enabled && PhysicalAddress >= Mtrrs[i].PhysicalAddressMin && PhysicalAddress <= Mtrrs[i].PhysicalAddressMax)
		{
			memory_type = Mtrrs[i].Type;
			break;
		}
	}

	return memory_type;
}