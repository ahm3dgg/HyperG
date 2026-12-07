#pragma once

#include <ntdef.h>
#include "HyperG_Types.hpp"

#pragma pack(push, 1)
typedef struct _DESCRIPTOR_TABLE_REGISTER
{
	u16 Limit;
	usize Base;
} DESCRIPTOR_TABLE_REGISTER, * PDESCRIPTOR_TABLE_REGISTER;
#pragma pack(pop, 1)

typedef union _SEGMENT_DESCRIPTOR
{
	u64 Value;

	struct
	{
		u64 SegmentLimitLow : 16;
		u64 BaseAddressLow : 16;
		u64 BaseAddressMid : 8;
		u64 SegmentType : 4;
		u64 DescriptorType : 1;
		u64 DPL : 2;
		u64 Present : 1;
		u64 SegmentLimitHigh : 4;
		u64 Available : 1;
		u64 LongMode : 1;
		u64 DefaultOpsize : 1;
		u64 Granularity : 1;
		u64 BaseAddressHigh : 8;
	};

}SEGMENT_DESCRIPTOR, *PSEGMENT_DESCRIPTOR;

typedef union _SEGMENT_DESCRIPTOR_ACCESS_RIGHTS
{
	u64 Value;

	struct  
	{
		u64 SegmentType : 4;
		u64 DescriptorType : 1;
		u64 DPL : 2;
		u64 Present : 1;
		u64 Reserved1 : 4;
		u64 Available : 1;
		u64 LongMode : 1;
		u64 DefaultOpSize : 1;
		u64 Granularity : 1;
		u64 Unusable : 1;
		u64 Reserved2 : 15;
	};

}SEGMENT_DESCRIPTOR_ACCESS_RIGHTS, *PSEGMENT_DESCRIPTOR_ACCESS_RIGHTS;

typedef struct _VMX_SEGMENT_DESCRIPTOR
{
	u16 Selector;
	u64 BaseAddress;
	u32 Limit;
	SEGMENT_DESCRIPTOR_ACCESS_RIGHTS AccessRights;
} VMX_SEGMENT_DESCRIPTOR, * PVMX_DESCRIPTOR;


typedef union _SEGMENT_SELECTOR
{
	u16 Value;

	struct
	{
		u16 RPL : 2;
		u16 TI : 1;
		u16 Index : 13;
	};

}SEGMENT_SELECTOR, *PSEGMENT_SELECTOR;

PSEGMENT_DESCRIPTOR
GetGdt();

DESCRIPTOR_TABLE_REGISTER
GetGdtr();

DESCRIPTOR_TABLE_REGISTER
GetLdtr();

VMX_SEGMENT_DESCRIPTOR
GetSegmentDescriptor(usize SegmentSelector);