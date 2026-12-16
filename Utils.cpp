#include "Utils.hpp"

usize TranslationUtils::VirtualToPhysical(void* VirtualAddress)
{
	return MmGetPhysicalAddress(VirtualAddress).QuadPart;
}

void* TranslationUtils::PhysicalToVirtual(u64 PhysicalAddress)
{
	PHYSICAL_ADDRESS physc = {};
	physc.QuadPart = PhysicalAddress;
	return MmGetVirtualForPhysical(physc);
}

NTSTATUS Parallel::Distribute(NTSTATUS(*CallBackRoutine)(void*), void* Context)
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

PVOID Ntos::GetSystemRoutine(const wchar_t* RoutineName)
{
	UNICODE_STRING routine = {};
	RtlInitUnicodeString(&routine, RoutineName);
	return MmGetSystemRoutineAddress(&routine);
}
