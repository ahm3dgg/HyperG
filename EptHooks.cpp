#include "EptHooks.hpp"
#include "Types.hpp"
#include "Utils.hpp"
#include "AsmRoutines.hpp"

#include <Zydis/Zydis.h>
#include <ntddk.h>

#pragma warning(disable: 4996)

static LIST_ENTRY gHookedFunctions;
static ZydisDecoder gZydisDecoder;
static bool EptHooksInitialized = false;

#pragma pack(push, 1)
typedef struct _TRAMPOLINE_CODE
{
	u8 nop;
	u8 jmp[6];
	u64 target;
} TRAMPOLINE_CODE, * PTRAMPOLINE_CODE;
#pragma pack(pop, 1)

PHOOKED_FUNCTION_ENTRY
EptNewHook(PVOID Target, PVOID Handler)
{
	if (!EptHooksInitialized)
	{
		InitializeListHead(&gHookedFunctions);
		ZydisDecoderInit(&gZydisDecoder, ZydisMachineMode::ZYDIS_MACHINE_MODE_LONG_64, ZydisStackWidth::ZYDIS_STACK_WIDTH_64);
		EptHooksInitialized = true;
	}

	ZydisDecodedInstruction instr = {};

	if (!ZYAN_SUCCESS(ZydisDecoderDecodeInstruction(&gZydisDecoder, nullptr, Target, ZYDIS_MAX_INSTRUCTION_LENGTH, &instr)) ||
		(instr.attributes & ZYDIS_ATTRIB_IS_RELATIVE))
	{
		return nullptr;
	}

	auto entry = (PHOOKED_FUNCTION_ENTRY)ExAllocatePool(NonPagedPool, sizeof(HOOKED_FUNCTION_ENTRY));

	if (!entry)
	{
		return nullptr;
	}

	entry->Function = Target;
	entry->Handler = Handler;
	entry->PagePhysical = TranslationUtils::VirtualToPhysical(PAGE_ALIGN(Target));

	TRAMPOLINE_CODE code = {
		0x90,
		{ 0xff, 0x25, 0x00, 0x00, 0x00, 0x00 },
		(usize)Target + instr.length
	};

	entry->Original = ExAllocatePool(NonPagedPoolExecute, instr.length + sizeof(code));

	if (!entry->Original)
	{
		ExFreePool(entry);
		return nullptr;
	}

	RtlCopyMemory(entry->Original, Target, instr.length);
	RtlCopyMemory((PVOID)((usize)entry->Original + instr.length), &code, sizeof(code));

	auto neighbour = EptGetHookEntryByPage(PAGE_ALIGN(Target));

	if (neighbour)
	{
		entry->ExecPage = neighbour->ExecPage;
	}
	else
	{
		entry->ExecPage = ExAllocatePool(NonPagedPool, PAGE_SIZE);

		if (!entry->ExecPage)
		{
			ExFreePool(entry->Original);
			ExFreePool(entry);
			return nullptr;
		}

		RtlCopyMemory(entry->ExecPage, PAGE_ALIGN(Target), PAGE_SIZE);
	}

	*(u8*)((usize)entry->ExecPage + BYTE_OFFSET(Target)) = 0xCC;

	InsertTailList(&gHookedFunctions, &entry->HookedFunctionListEntry);

	return entry;
}

PHOOKED_FUNCTION_ENTRY
EptGetHookEntryByPage(PVOID Target)
{
	for (auto entry = gHookedFunctions.Flink; entry != &gHookedFunctions; entry = entry->Flink)
	{
		auto hooked_function = CONTAINING_RECORD(entry, HOOKED_FUNCTION_ENTRY, HookedFunctionListEntry);

		if (PAGE_ALIGN(hooked_function->Function) == Target)
		{
			return hooked_function;
		}
	}

	return nullptr;
}

PHOOKED_FUNCTION_ENTRY
EptGetHookEntryByAddress(PVOID Target)
{
	for (auto entry = gHookedFunctions.Flink; entry != &gHookedFunctions; entry = entry->Flink)
	{
		auto hooked_function = CONTAINING_RECORD(entry, HOOKED_FUNCTION_ENTRY, HookedFunctionListEntry);

		if (hooked_function->Function == Target)
		{
			return hooked_function;
		}
	}

	return nullptr;
}

PHOOKED_FUNCTION_ENTRY
EptGetHookEntryByPhysical(u64 PhysicalAddress)
{
	for (auto entry = gHookedFunctions.Flink; entry != &gHookedFunctions; entry = entry->Flink)
	{
		auto hooked_function = CONTAINING_RECORD(entry, HOOKED_FUNCTION_ENTRY, HookedFunctionListEntry);

		if (hooked_function->PagePhysical == (PhysicalAddress & ~0xFFFULL))
		{
			return hooked_function;
		}
	}

	return nullptr;
}

void
EptApplyHooks(PVCPU VCpu)
{
	for (auto entry = gHookedFunctions.Flink; entry != &gHookedFunctions; entry = entry->Flink)
	{
		auto hook = CONTAINING_RECORD(entry, HOOKED_FUNCTION_ENTRY, HookedFunctionListEntry);
		auto epte = EptGetPte(VCpu, hook->PagePhysical);

		epte->Read = 0;
		epte->Write = 0;
		epte->Execute = 1;
		epte->PageFrameNumber = TranslationUtils::VirtualToPhysical(hook->ExecPage) >> PAGE_SHIFT;
	}

	INV_EPT_DESCRIPTOR invept_desc = {};
	AsmInvept(InvEptType::GlobalInvalidation, &invept_desc);
}

void* EptHookGetOriginal(PVOID Target)
{
	auto entry = EptGetHookEntryByAddress(Target);
	return entry->Original;
}
