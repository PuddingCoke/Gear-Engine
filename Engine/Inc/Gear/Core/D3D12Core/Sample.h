#pragma once

#ifndef _GEAR_CORE_D3D12CORE_SAMPLE_H_
#define _GEAR_CORE_D3D12CORE_SAMPLE_H_

#include <cstdint>

namespace Gear::Core::D3D12Core::SAMPLE
{
	bool isValidSampleCount(const uint32_t sampleCount);

	bool isValidSampleQuality(const uint32_t sampleQuality);

	uint32_t getSampleCount(const uint32_t sampleLevel);

	uint32_t getSampleCountIndex(const uint32_t sampleCount);

	uint32_t getSampleQualityIndex(const uint32_t sampleQuality);

	uint32_t getSampleCountBits();

	uint32_t getSampleQualityBits();

	uint32_t getMaxSampleLevel();

	uint32_t getMaxSampleQuality();
}

#endif // !_GEAR_CORE_D3D12CORE_SAMPLE_H_
