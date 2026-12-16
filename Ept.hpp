#pragma once

#include "Vmm.hpp"

void
EptInitialize(PVCPU VCPU);

PEPT_COMMON_ENTRY
EptBuild(PVCPU VCPU, PEPT_COMMON_ENTRY Table, usize TableLevel, u64 PhysicalAddress);

PEPT_PTE
VmmEptGetEntry(PVCPU VCPU, u64 GuestPhysicalAddress);

void
EptFree(PEPT_COMMON_ENTRY Table, u64 TableLevel);