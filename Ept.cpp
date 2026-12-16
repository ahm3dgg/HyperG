#include "Ept.hpp"
#include "Utils.hpp"
#include "Logger.hpp"
#include "Mtrrs.hpp"

void
EptInitialize(PVCPU VCPU)
{
	usize physc_memory_ranges_count = 0;

	auto physc_memory_ranges = MmGetPhysicalMemoryRanges();

	VCPU->pml4 = reinterpret_cast<PEPT_EPML4E>(ExAllocatePool(NonPagedPool, PAGE_SIZE));

	if (!VCPU->pml4)
	{
		return;
	}

	RtlSecureZeroMemory(VCPU->pml4, PAGE_SIZE);

	for (;;)
	{
		auto physc_memory_range = physc_memory_ranges[physc_memory_ranges_count];

		if (!physc_memory_range.BaseAddress.QuadPart && !physc_memory_range.NumberOfBytes.QuadPart)
		{
			break;
		}

		physc_memory_ranges_count++;

		auto page_count = static_cast<u64>(physc_memory_range.NumberOfBytes.QuadPart) / PAGE_SIZE;

		for (u64 pagei = 0ULL; pagei < page_count; pagei++)
		{
			auto page_address = physc_memory_range.BaseAddress.QuadPart + pagei * PAGE_SIZE;

			auto epte = EptBuild(
				VCPU,
				reinterpret_cast<PEPT_COMMON_ENTRY>(VCPU->pml4),
				4,
				page_address);

			if (!epte)
			{
				Logger::LogAndPause("Failed to construct EPT structures for %llx\n", page_address);
			}
		}
	}

	ExFreePool(physc_memory_ranges);
}

PEPT_COMMON_ENTRY
EptBuild(PVCPU VCPU, PEPT_COMMON_ENTRY Table, usize TableLevel, u64 PhysicalAddress)
{
	GUEST_PHYSICAL_ADDRESS gpa{ PhysicalAddress };

	switch (TableLevel)
	{
	case 4:
	{
		// PML4 (512 GB)
		auto& pml4e = Table[gpa._4KB.PML4Index];

		if (!pml4e.Value)
		{
			auto pdpt = reinterpret_cast<PEPT_COMMON_ENTRY>(ExAllocatePool(NonPagedPool, PAGE_SIZE));

			if (!pdpt)
			{
				return nullptr;
			}

			RtlSecureZeroMemory(pdpt, PAGE_SIZE);

			pml4e.Read = 1;
			pml4e.Write = 1;
			pml4e.Execute = 1;
			pml4e.PageFrameNumber = TranslationUtils::VirtualToPhysical(pdpt) >> PAGE_SHIFT;
		}

		auto pdpt = reinterpret_cast<PEPT_COMMON_ENTRY>(TranslationUtils::PhysicalToVirtual(pml4e.PageFrameNumber << PAGE_SHIFT));
		return EptBuild(VCPU, pdpt, TableLevel - 1, PhysicalAddress);

	} break;

	case 3:
	{
		// PDPT (1GB)

		auto& pdpte = Table[gpa._4KB.PageDirectoryPointerIndex];

		if (!pdpte.Value)
		{
			auto pd = reinterpret_cast<PEPT_COMMON_ENTRY>(ExAllocatePool(NonPagedPool, PAGE_SIZE));

			if (!pd)
			{
				return nullptr;
			}

			RtlSecureZeroMemory(pd, PAGE_SIZE);

			pdpte.Read = 1;
			pdpte.Write = 1;
			pdpte.Execute = 1;
			pdpte.PageFrameNumber = TranslationUtils::VirtualToPhysical(pd) >> PAGE_SHIFT;
		}

		auto pd = reinterpret_cast<PEPT_COMMON_ENTRY>(TranslationUtils::PhysicalToVirtual(pdpte.PageFrameNumber << PAGE_SHIFT));
		return EptBuild(VCPU, pd, TableLevel - 1, PhysicalAddress);

	} break;

	case 2:
	{
		// PD (2MB)
		auto& pde = Table[gpa._4KB.PageDirectoryIndex];

		if (!pde.Value)
		{
			auto pt = reinterpret_cast<PEPT_COMMON_ENTRY>(ExAllocatePool(NonPagedPool, PAGE_SIZE));

			if (!pt)
			{
				return nullptr;
			}

			RtlSecureZeroMemory(pt, PAGE_SIZE);

			pde.Read = 1;
			pde.Write = 1;
			pde.Execute = 1;
			pde.PageFrameNumber = TranslationUtils::VirtualToPhysical(pt) >> PAGE_SHIFT;
		}

		auto pt = reinterpret_cast<PEPT_COMMON_ENTRY>(TranslationUtils::PhysicalToVirtual(pde.PageFrameNumber << PAGE_SHIFT));
		return EptBuild(VCPU, pt, TableLevel - 1, PhysicalAddress);

	} break;

	case 1:
	{
		// PT (4KB)

		auto& pte = Table[gpa._4KB.PageTableIndex];

		if (!pte.Value)
		{
			pte.Read = 1;
			pte.Write = 1;
			pte.Execute = 1;
			pte.PageFrameNumber = PhysicalAddress >> PAGE_SHIFT;
			pte.MemoryType = MtrrGetMemoryTypeByAddress(PhysicalAddress);
		}

		return &pte;
	};
	default:
	{
		Logger::LogAndPause("");
		return nullptr;
	}
	}
}


PEPT_PTE
EptGetEntry(PVCPU VCPU, u64 GuestPhysicalAddress)
{
	auto pml4 = VCPU->pml4;

	GUEST_PHYSICAL_ADDRESS gpa{ GuestPhysicalAddress };

	auto pdpt = reinterpret_cast<PEPT_COMMON_ENTRY>(TranslationUtils::PhysicalToVirtual(
		pml4[gpa._4KB.PML4Index].PageFrameNumber << PAGE_SHIFT
	));

	auto pde = reinterpret_cast<PEPT_COMMON_ENTRY>(TranslationUtils::PhysicalToVirtual(
		pdpt[gpa._4KB.PageDirectoryPointerIndex].PageFrameNumber << PAGE_SHIFT
	));

	auto pt = reinterpret_cast<PEPT_PTE>(TranslationUtils::PhysicalToVirtual(
		pde[gpa._4KB.PageDirectoryIndex].PageFrameNumber << PAGE_SHIFT
	));

	return &pt[gpa._4KB.PageTableIndex];
}


void
EptFree(PEPT_COMMON_ENTRY Table, u64 TableLevel)
{
	for (usize i = 0; i < 512; i++)
	{
		auto entry = Table[i];

		if (entry.PageFrameNumber)
		{
			auto sub_table = reinterpret_cast<PEPT_COMMON_ENTRY>(
				TranslationUtils::PhysicalToVirtual(entry.PageFrameNumber << PAGE_SHIFT));

			switch (TableLevel)
			{
			case 4:	// Table = PML4, SubTable = PDPT
			case 3: // Table = PDPT, SubTable = PD
			{
				EptFree(sub_table, TableLevel - 1);
			} break;

			case 2:	// Table = PD, SubTable = PT
			{
				ExFreePool(sub_table);
			} break;
			}
		}
	}

	ExFreePool(Table);
}
