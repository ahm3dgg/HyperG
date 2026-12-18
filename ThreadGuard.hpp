#pragma once
#include <ntddk.h>

struct ThreadGuard
{
	static bool EnterMonitor() noexcept
	{
		PVOID self = KeGetCurrentThread();
		for (auto& slot : m_threads)
			if (slot == self) return false;

		if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
		{
			const ULONG cpu = KeGetCurrentProcessorNumberEx(nullptr);
			if (cpu >= kMaxCpus || m_cpus[cpu]) return false;
			m_cpus[cpu] = true;
			return true;
		}

		for (auto& slot : m_threads)
			if (!InterlockedCompareExchangePointer(&slot, self, nullptr))
				return true;

		return false;
	}

	static void LeaveMonitor() noexcept
	{
		PVOID self = KeGetCurrentThread();
		for (auto& slot : m_threads)
			if (slot == self)
			{
				InterlockedExchangePointer(&slot, nullptr);
				return;
			}

		m_cpus[KeGetCurrentProcessorNumberEx(nullptr)] = false;
	}

private:
	static constexpr ULONG kThreadSlots = 256;
	static constexpr ULONG kMaxCpus = 2048;
	static inline PVOID volatile m_threads[kThreadSlots]{};
	static inline volatile bool m_cpus[kMaxCpus]{};
};