#pragma once

#ifndef _GEAR_CORE_D3D12CORE_SAMPLE_H_
#define _GEAR_CORE_D3D12CORE_SAMPLE_H_

#include <cstdint>

#include <directx/dxgiformat.h>

namespace Gear::Core::D3D12Core::SAMPLE
{
	bool isValidSampleCount(const uint32_t sampleCount);

	bool isValidSampleQuality(const uint32_t sampleQuality);

	bool isValidSampleCount(const DXGI_FORMAT format, const uint32_t sampleCount);

	bool isValidSampleQuality(const DXGI_FORMAT format,
	                          const uint32_t sampleCount,
	                          const uint32_t sampleQuality);

	uint32_t getSampleCount(const uint32_t sampleLevel);

	uint32_t getSampleCountIndex(const uint32_t sampleCount);

	uint32_t getSampleQualityIndex(const uint32_t sampleQuality);

	uint32_t getSampleCountBits();

	uint32_t getSampleQualityBits();

	uint32_t getMaxSampleLevel();

	uint32_t getMaxSampleQuality();

	uint32_t getMaxSampleLevel(const DXGI_FORMAT format);

	uint32_t getMaxSampleQuality(const DXGI_FORMAT format, const uint32_t sampleCount);
}

#endif // !_GEAR_CORE_D3D12CORE_SAMPLE_H_
