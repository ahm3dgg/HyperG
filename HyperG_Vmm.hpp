#pragma once

#include "HyperG_Types.hpp"

typedef struct _ADDRESS
{
	usize Physical;
	usize Virtual;
}ADDRESS, * PADDRESS;

typedef struct _VCPU
{
	ADDRESS Vmxon;
	ADDRESS Vmcs;
}VCPU, * PVCPU;