# HyperG

HyperG is a Simple Intel VT-X Hypervisor Framework with a Goal to Assist with Reverse Engineering and System Debugging.
It for example has the ability to insert your own VM Exit Handler and have EPT Hooks.

for example to add a custom vm-exit handler you will do

```cpp
	VmmOverrideVmExitHandler(
		VmExitReason::MonitorTrapFlag,
		[](PVCPU VCpu, PGUEST_CONTEXT GuestContext, bool* AdvanceRip) -> bool
		{
			UNREFERENCED_PARAMETER(GuestContext);

			auto hook = VCpu->SteppedHook;

			if (hook)
			{
				auto epte = EptGetPte(VCpu, hook->PagePhysical);

				epte->Read = 0;
				epte->Write = 0;
				epte->PageFrameNumber = TranslationUtils::VirtualToPhysical(hook->ExecPage) >> PAGE_SHIFT;

				VCpu->SteppedHook = nullptr;

				INV_EPT_DESCRIPTOR invept_desc = {};
				AsmInvept(InvEptType::GlobalInvalidation, &invept_desc);
			}

			VmmDisableMTF();

			*AdvanceRip = false;
			return true;
		}
	);
```

for EPT Hooks you can do a pre-call, post-call or complete replacement, for instance this is a PreCall

```cpp
	if (!EptNewHook(
		Ntos::GetSystemRoutine(L"ZwQueryInformationProcess"), 
		Hooks::HookPreCall<Hooks::ZwQueryInformationProcess>(L"ZwQueryInformationProcess")))
	{
		return STATUS_UNSUCCESSFUL;
	}
```

By default hooks will return the original function return value,
but want to alter an argument and alter the function return value ? attach references and use `Hooks::PostResult` !

```cpp
	NTSTATUS Hooks::PsSetCreateProcessNotifyRoutineEx(
	   NTSTATUS&						  NtStatus,
	   PCREATE_PROCESS_NOTIFY_ROUTINE_EX& NotifyRoutine,
	   BOOLEAN                            Remove)
	{
		NotifyRoutine = FakeNotifyRoutine;
		NtStatus = STATUS_SUCCESS;
		return NtStatus;		// just required to match the function prototype.
	}
```

The Motivation for this project came when I decided to build a Time Trave Debugger but on an entire System-Level,
I for sure haven't reached that yet, but I am building the base for it.

I studied and read SimpleVisor and HyperPlatform to learn many of the things I am doing here.