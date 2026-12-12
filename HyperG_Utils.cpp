#include "HyperG_Utils.hpp"

_Use_decl_annotations_
NTSTATUS
UtilForEachProcessor(NTSTATUS(*CallBackRoutine)(PVOID), PVOID Context)
{
	PAGED_CODE();

	auto number_of_processors = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);

	for (ULONG processor_index = 0; processor_index < number_of_processors; processor_index++)
	{
		PROCESSOR_NUMBER processor_number = {};

		auto status = KeGetProcessorNumberFromIndex(processor_index, &processor_number);

		if (!NT_SUCCESS(status))
		{
			return status;
		}

		GROUP_AFFINITY affinity = {};
		affinity.Group = processor_number.Group;
		affinity.Mask = 1ull << processor_number.Number;
		GROUP_AFFINITY previous_affinity = {};

		KeSetSystemGroupAffinityThread(&affinity, &previous_affinity);

		status = CallBackRoutine(Context);

		KeRevertToUserGroupAffinityThread(&previous_affinity);

		if (!NT_SUCCESS(status))
		{
			return status;
		}
	}

	return STATUS_SUCCESS;
}

u64
UtilVirtualToPhysical(void* VirtualAddress)
{
	return MmGetPhysicalAddress(VirtualAddress).QuadPart;
}

PVOID
UtilPhysicalToVirtual(u64 PhysicalAddress)
{
	PHYSICAL_ADDRESS pa {};
	pa.QuadPart = PhysicalAddress;
	return MmGetVirtualForPhysical(pa);
}