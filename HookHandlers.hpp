#pragma once
#include <ntddk.h>
#include "EptHooks.hpp"
#include "Utils.hpp"

namespace Hooks
{
	template <typename T> constexpr bool IsVoid = false;
	template <>           constexpr bool IsVoid<void> = true;

	template <typename T> struct NoRefT { using Type = T; };
	template <typename T> struct NoRefT<T&> { using Type = T; };
	template <typename T> using  NoRef = typename NoRefT<T>::Type;

	enum class When { Pre, Post, Replace };

	template <When W, auto Monitor, typename Sig = decltype(Monitor)>
	struct Thunk;

	template <When W, auto Monitor, typename R, typename... A>
	struct Thunk<W, Monitor, R(*)(A...)>
	{
		static inline void* Target = nullptr;

		static R Call(NoRef<A>... args)
		{
			if constexpr (W == When::Replace)
			{
				return Monitor(args...);
			}
			else
			{
				auto original = reinterpret_cast<R(*)(NoRef<A>...)>(
					EptGetHookEntryByAddress(Target)->Original);

				if constexpr (W == When::Pre)
				{
					Monitor(args...);
					return original(args...);
				}
				else if constexpr (IsVoid<R>)
				{
					original(args...);
					Monitor(args...);
				}
				else
				{
					R result = original(args...);
					Monitor(args...);
					return result;
				}
			}
		}
	};

	template <auto Monitor, typename Sig = decltype(Monitor)>
	struct ResultThunk;

	template <auto Monitor, typename MonitorRet, typename R, typename... A>
	struct ResultThunk<Monitor, MonitorRet(*)(R, A...)>
	{
		static inline void* Target = nullptr;

		static NoRef<R> Call(NoRef<A>... args)
		{
			auto original = reinterpret_cast<NoRef<R>(*)(NoRef<A>...)>(
				EptGetHookEntryByAddress(Target)->Original);

			NoRef<R> result = original(args...);
			Monitor(result, args...);
			return result;
		}
	};

	template <When W, auto Monitor>
	auto Make(const wchar_t* TargetName)
	{
		Thunk<W, Monitor>::Target = Ntos::GetSystemRoutine(TargetName);
		return &Thunk<W, Monitor>::Call;
	}

	template <auto M> auto HookPreCall(const wchar_t* n) { return Make<When::Pre, M>(n); }
	template <auto M> auto HookPostCall(const wchar_t* n) { return Make<When::Post, M>(n); }
	template <auto M> auto HookReplace(const wchar_t* n) { return Make<When::Replace, M>(n); }

	template <auto M> auto HookPostResult(const wchar_t* n)
	{
		ResultThunk<M>::Target = Ntos::GetSystemRoutine(n);
		return &ResultThunk<M>::Call;
	}

	NTSTATUS
	ZwQueryInformationProcess(
		HANDLE           ProcessHandle,
		PROCESSINFOCLASS ProcessInformationClass,
		PVOID            ProcessInformation,
		ULONG            ProcessInformationLength,
		PULONG           ReturnLength
	);

	VOID 
	ExFreePoolWithTag(
		PVOID P,
		ULONG Tag
	);
}