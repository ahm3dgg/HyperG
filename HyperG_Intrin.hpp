#pragma once

#include "HyperG_Types.hpp"
#include "HyperG_X86Structs.hpp"
#include "HyperG_x86MSRs.hpp"
#include <ntdef.h>

VOID
VmWrite(VmcsField Field, usize Value);

usize
VmRead(VmcsField Field);

u8
VmxOn(usize Vmxon);

u8
VmLaunch();

u8
VmPtrld(usize Vmcs);

u8
VmClear(usize Vmcs);

VOID
VmxOff();

u64
ReadCr0();

u64
ReadCr4();

u64
ReadCr3();

VOID
WriteCr0(u64 NewValue);

VOID
WriteCr4(u64 NewValue);

VOID
WriteCr3(u64 NewValue);

usize
ReadMsr(MSR Msr);

usize
ReadRflags();

usize
SegmentLimit(usize SegmentSelector);

VOID
WriteMsr(MSR Msr, usize Value);