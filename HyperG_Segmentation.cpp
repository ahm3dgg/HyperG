#include "HyperG_Segmentation.hpp"
#include "HyperG_AsmDecls.hpp"
#include "HyperG_Intrin.hpp"
#include <intrin.h>

PSEGMENT_DESCRIPTOR GetGdt()
{
	DESCRIPTOR_TABLE_REGISTER gdtr = {};
	AsmReadGDT(&gdtr);
	return reinterpret_cast<PSEGMENT_DESCRIPTOR>(gdtr.Base);
}

DESCRIPTOR_TABLE_REGISTER GetGdtr()
{
	DESCRIPTOR_TABLE_REGISTER gdtr = {};
	AsmReadGDT(&gdtr);
	return gdtr;
}

VMX_SEGMENT_DESCRIPTOR GetSegmentDescriptor(usize SegmentSelector)
{
	VMX_SEGMENT_DESCRIPTOR seg_desc = {};
	SEGMENT_SELECTOR sel{ static_cast<u16>(SegmentSelector) };

	seg_desc.Selector = sel.Value;

	if (sel.Value == 0 || sel.TI != 0)
	{
		seg_desc.AccessRights.Unusable = 1;
		return seg_desc;
	}

	auto seg = &GetGdt()[sel.Index];

	seg_desc.BaseAddress = (u64)seg->BaseAddressHigh << 24 |
		(u64)seg->BaseAddressMid << 16 |
		(u64)seg->BaseAddressLow;

	if (seg->DescriptorType == 0)
	{
		seg_desc.BaseAddress |= (u64)reinterpret_cast<u32*>(seg)[2] << 32;
	}

	seg_desc.Limit = SegmentLimit(sel.Value);
	seg_desc.AccessRights.Value = (AsmLoadAccessRightsByte(sel.Value) >> 8) & 0xF0FF;
	return seg_desc;
}