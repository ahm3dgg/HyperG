#pragma once

#include <ntddk.h>

struct NtAtomic
{
	static void* Load(void** cell) noexcept
	{
		return ReadPointerAcquire(reinterpret_cast<void* volatile*>(cell));
	}

	static void Store(void** cell, void* v) noexcept
	{
		WritePointerRelease(reinterpret_cast<void* volatile*>(cell), v);
	}

	static void* CompareExchange(void** cell, void* expected, void* desired) noexcept
	{
		return InterlockedCompareExchangePointer(
			reinterpret_cast<void* volatile*>(cell), desired, expected);
	}
};