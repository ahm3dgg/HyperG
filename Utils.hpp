#pragma once

#include "Types.hpp"
#include <ntddk.h>

namespace TranslationUtils
{
	usize VirtualToPhysical(void* VirtualAddress);
	void* PhysicalToVirtual(u64 PhysicalAddress);
}

namespace Parallel
{
	NTSTATUS Distribute(NTSTATUS(*CallBackRoutine)(void*), void* Context);
}

namespace Ntos
{
	PVOID GetSystemRoutine(const wchar_t* RoutineName);
}