# HyperG

> Built with inspiration from [SimpleVisor](https://github.com/ionescu007/SimpleVisor) by Alex Ionescu and [HyperPlatform](https://github.com/tandasat/HyperPlatform) by Satoshi Tanda.

HyperG is a simple Intel VT-x hypervisor framework built to assist with reverse engineering and system debugging.

## Features (Currently)

- **Custom VM-Exit handlers**: override the handler for any VM-exit reason with your own.
- **EPT hooks**: hook functions with a pre-call, a post-call, or a complete replacement.

## Usage

### Custom VM-Exit Handler

Use `VmmOverrideVmExitHandler` to register your own handler for a given exit reason. This example handles the Monitor Trap Flag exit:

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

### EPT Hooks

EPT hooks can run before the original function (pre-call), after it (post-call), or replace it entirely. This example installs a post-call hook on `ZwQueryInformationProcess`:

```cpp
if (!EptNewHook(
    Ntos::GetSystemRoutine(L"ZwQueryInformationProcess"),
    EptHook::PostCall<ZwQueryInformationProcess, Hooks::ZwQueryInformationProcess, L"ZwQueryInformationProcess">()))
{
    return STATUS_UNSUCCESSFUL;
}
```

For the other hook types and how they're declared, see the comment at the top of [`HookGen.hpp`](HookGen.hpp).

## Motivation

HyperG started from the idea of building a time-travel debugger at the level of an entire system. I'm not there yet, but this project is the foundation I'm building toward it.

## Credits

Much of what I know about VT-x and hypervisor design came from studying these projects:

- [SimpleVisor](https://github.com/ionescu007/SimpleVisor) by Alex Ionescu
- [HyperPlatform](https://github.com/tandasat/HyperPlatform) by Satoshi Tanda