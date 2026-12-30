#pragma once

#ifndef _GEAR_CORE_D3D12CORE_SAMPLE_INTERNAL_H_
#define _GEAR_CORE_D3D12CORE_SAMPLE_INTERNAL_H_

#include <cstdint>

namespace Gear::Core::D3D12Core::SAMPLE::Internal
{
	void initialize();

	uint32_t getMaxSampleCount();
}

#endif // !_GEAR_CORE_D3D12CORE_SAMPLE_INTERNAL_H_
