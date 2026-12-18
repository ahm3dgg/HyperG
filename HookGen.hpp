/// Real Talk here, this file was written by Claude Sonnet 5.5
/// Because there is no way I could have sit down and written This by my self.
/// I basically told Claude how I wanted the api look, and it rolled this Modern C++ Pro Max Code
/// though the code is still reviewed and edited a bit by me as well
/// 
/// Important part here is the following, the handler prototype is what defines How the function will be generated
/// 
///   HookPreCall      void M(args...)             a pre-call is just a function that returns void and takes no return value
///
///   HookPostCall     void M(args...)             runs after the original, no alter to return value
///                    void M(const R&, args...)   same, inspects the return value
///                    R    M(const R&, args...)   same, alters the return value
///					   R    M(args...)			   same, returns value without inspecting the original return value
///                    (void targets: only void M(args...))
///
///   HookReplace      R    M(args...)             totally replaces the original function, so has to return its own value

#pragma once

#include <stddef.h>
#include <intrin.h>

namespace HookGen
{
	enum class When { Pre, Post, Replace };

	template <size_t N>
	struct FixedWString
	{
		wchar_t Value[N]{};
		constexpr FixedWString(const wchar_t(&s)[N]) noexcept
		{
			for (size_t i = 0; i < N; ++i) Value[i] = s[i];
		}
	};

	namespace detail
	{
		template <typename T> constexpr bool IsVoid = false;
		template <>           constexpr bool IsVoid<void> = true;
		template <typename A, typename B> constexpr bool IsSame = false;
		template <typename A>             constexpr bool IsSame<A, A> = true;
		template <typename T> constexpr bool IsRef = false;
		template <typename T> constexpr bool IsRef<T&> = true;
		template <typename T> constexpr bool IsRef<T&&> = true;

		template <typename T> T&& Declval() noexcept;

		template <auto M, typename... P>
		concept Callable = requires { M(Declval<P>()...); };

		template <auto M, typename... P>
		using ResultOf = decltype(M(Declval<P>()...));
	}

	template <typename A>
	concept AtomicOps = requires(void** cell, void* v)
	{
		requires detail::IsSame<decltype(A::Load(cell)), void*>;
		A::Store(cell, v);
		requires detail::IsSame<decltype(A::CompareExchange(cell, v, v)), void*>;
	};

	template <typename B>
	concept HookBackend = requires(const wchar_t* name, void* target)
	{
		requires AtomicOps<typename B::Atomic>;
		requires detail::IsSame<decltype(B::ResolveTarget(name)), void*>;
		requires detail::IsSame<decltype(B::GetOriginal(target)), void*>;
		requires detail::IsSame<decltype(B::EnterMonitor()), bool>;
		B::LeaveMonitor();
	};

	namespace detail
	{
		template <HookBackend B>
		struct MonitorScope
		{
			bool Active;
			MonitorScope() noexcept : Active(B::EnterMonitor()) {}
			~MonitorScope() { if (Active) B::LeaveMonitor(); }
			MonitorScope(const MonitorScope&) = delete;
			MonitorScope& operator=(const MonitorScope&) = delete;
			explicit operator bool() const noexcept { return Active; }
		};

		template <HookBackend B, typename R, When W, auto Monitor, auto Name, typename... A>
		struct ThunkImpl
		{
			static_assert((!IsRef<A> && ...) && !IsRef<R>,
				"Use the target's real ABI types (no references)");

			using Fn = R(*)(A...);
			using DetourFn = Fn;
			using Atomic = typename B::Atomic;

			static inline constinit void* TargetPtr = nullptr;
			static inline constinit void* OriginalPtr = nullptr;

			static bool Bind(void* target) noexcept
			{
				void* previous = Atomic::CompareExchange(&TargetPtr, nullptr, target);
				return !previous || previous == target;
			}

			static Fn Resolve() noexcept
			{
				void* target = Atomic::Load(&TargetPtr);
				if (!target) return nullptr;
				void* original = B::GetOriginal(target);
				if (original) Atomic::Store(&OriginalPtr, original);
				return reinterpret_cast<Fn>(original);
			}

			static Fn Original() noexcept
			{
				void* cached = Atomic::Load(&OriginalPtr);
				return cached ? reinterpret_cast<Fn>(cached) : Resolve();
			}

			static void Invalidate() noexcept { Atomic::Store(&OriginalPtr, nullptr); }

			static R Call(A... args)
			{
				if constexpr (W == When::Replace)
				{
					static_assert(Callable<Monitor, A&...>, "Bad Replace monitor parameters");
					return Monitor(args...);
				}
				else
				{
					Fn original = Original();
					if (!original) __fastfail(5);

					if constexpr (W == When::Pre)
					{
						static_assert(Callable<Monitor, A&...>, "Bad Pre monitor parameters");
						static_assert(IsVoid<ResultOf<Monitor, A&...>>,
							"Pre monitor must return void");
						{
							MonitorScope<B> scope;
							if (scope) Monitor(args...);
						}
						return original(args...);
					}

					else if constexpr (IsVoid<R>)
					{
						static_assert(Callable<Monitor, A&...>, "Bad Post monitor parameters");
						static_assert(IsVoid<ResultOf<Monitor, A&...>>,
							"Post monitor for a void target must return void");
						original(args...);
						MonitorScope<B> scope;
						if (scope) Monitor(args...);
					}

					else
					{
						R result = original(args...);

						if constexpr (Callable<Monitor, const R&, A&...>)
						{
							using Ret = ResultOf<Monitor, const R&, A&...>;
							static_assert(IsVoid<Ret> || IsSame<Ret, R>,
								"Post monitor must return void or exactly R");

							MonitorScope<B> scope;
							if constexpr (IsSame<Ret, R>)
							{
								if (scope) return Monitor(static_cast<const R&>(result), args...);
							}
							else
							{
								if (scope) Monitor(static_cast<const R&>(result), args...);
							}
						}
						
						else
						{
							static_assert(Callable<Monitor, A&...>, "Bad Post monitor parameters");

							using Ret = ResultOf<Monitor, A&...>;

							MonitorScope<B> scope;
							if constexpr (IsSame<Ret, R>)
							{
								if (scope) return Monitor(args...);
							}

							else
							{
								if (scope) Monitor(args...);
							}
						}

						return result;
					}
				}
			}
		};
	}

	template <HookBackend B, typename Fn, When W, auto Monitor, auto Name>
	struct Thunk;

	template <HookBackend B, typename R, typename... A, When W, auto Monitor, auto Name>
	struct Thunk<B, R(*)(A...), W, Monitor, Name>
		: detail::ThunkImpl<B, R, W, Monitor, Name, A...> {
	};

	template <HookBackend B, typename R, typename... A, When W, auto Monitor, auto Name>
	struct Thunk<B, R(*)(A...) noexcept, W, Monitor, Name>
		: detail::ThunkImpl<B, R, W, Monitor, Name, A...> {
	};

	template <HookBackend B>
	struct Framework
	{
		template <When W, auto Target, auto M, FixedWString Name>
		using ThunkFor = Thunk<B, decltype(Target), W, M, Name>;

		template <auto Target, auto M, FixedWString Name>
		static auto PreCall() { return Make<When::Pre, Target, M, Name>(); }

		template <auto Target, auto M, FixedWString Name>
		static auto PostCall() { return Make<When::Post, Target, M, Name>(); }

		template <auto Target, auto M, FixedWString Name>
		static auto Replace() { return Make<When::Replace, Target, M, Name>(); }

	private:
		template <When W, auto Target, auto M, FixedWString Name>
		static auto Make() -> typename ThunkFor<W, Target, M, Name>::DetourFn
		{
			using T = ThunkFor<W, Target, M, Name>;
			void* target = B::ResolveTarget(Name.Value);
			if (!target || !T::Bind(target)) return nullptr;
			return &T::Call;
		}
	};
}