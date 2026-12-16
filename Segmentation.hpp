#pragma once

#include "IA32.hpp"

PSEGMENT_DESCRIPTOR
GetGdt();

DESCRIPTOR_TABLE_REGISTER
GetGdtr();

DESCRIPTOR_TABLE_REGISTER
GetLdtr();

VMX_SEGMENT_DESCRIPTOR
GetSegmentDescriptor(usize SegmentSelector);