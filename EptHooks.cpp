#include "EptHooks.hpp"
#include "Types.hpp"
#include <Zydis/Zydis.h>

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
} TRAMPOLINE_CODE, *PTRAMPOLINE_CODE;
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

	PHOOKED_FUNCTION_ENTRY entry =
		(PHOOKED_FUNCTION_ENTRY)ExAllocatePool(NonPagedPool, sizeof(HOOKED_FUNCTION_ENTRY));

	if (!entry)
	{
		return nullptr;
	}

	entry->Function = Target;
	entry->Handler = Handler;
	entry->ExecPage = ExAllocatePool(NonPagedPool, PAGE_SIZE);
	
	if (!entry->ExecPage)
	{
		return nullptr;
	}

	entry->RWPage = ExAllocatePool(NonPagedPool, PAGE_SIZE);

	if (!entry->RWPage)
	{
		return nullptr;
	}

	RtlCopyMemory(entry->ExecPage, Target, PAGE_SIZE);
	RtlCopyMemory(entry->RWPage, Target, PAGE_SIZE);

	ZydisDecodedInstruction instr = {};
	ZydisDecoderDecodeInstruction(&gZydisDecoder, nullptr, Target, ZYDIS_MAX_INSTRUCTION_LENGTH, &instr);

	TRAMPOLINE_CODE code = {
		0x90,
		{ 0xff, 0x25, 0x00, 0x00, 0x00, 0x00 },
		(usize)Target + instr.length
	};

	entry->Original = ExAllocatePool(NonPagedPoolExecute, instr.length + sizeof(code));

	if (!entry->Original)
	{
		return nullptr;
	}

	RtlCopyMemory(entry->Original, Target, instr.length);
	RtlCopyMemory((PVOID)((usize)entry->Original + instr.length), &code, sizeof(code));

	*(u8*)((usize)entry->ExecPage + BYTE_OFFSET(Target)) = 0xCC;

	InsertTailList(&gHookedFunctions, &entry->HookedFunctionListEntry);

	KeInvalidateAllCaches();

	return entry;
}

PHOOKED_FUNCTION_ENTRY
EptHookGetEntry(PVOID Target)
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