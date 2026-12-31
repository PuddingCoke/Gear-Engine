#include <Gear/Core/D3D12Core/Sample.h>

#include <Gear/Core/D3D12Core/Internal/SampleInternal.h>

#include <Gear/Core/FMT.h>

#include <Gear/Core/GraphicsDevice.h>

#include <Gear/Utils/Log.h>

#include <Gear/Utils/Math.h>

namespace Gear::Core::D3D12Core::SAMPLE
{
	namespace
	{
		constexpr uint32_t sampleLevelCount = 6u;

		static_assert((1u << (sampleLevelCount - 1u)) == D3D12_MAX_MULTISAMPLE_SAMPLE_COUNT,
		              "sampleLevelCount与D3D12_MAX_MULTISAMPLE_SAMPLE_COUNT不匹配");

		uint32_t sampleQualityLevelCountTable[FMT::formatTableLength][sampleLevelCount] = {};

		uint32_t maxSampleCount = 1u;

		uint32_t maxQuality = 0u;

		uint32_t sampleCountBits = 0u;

		uint32_t sampleQualityBits = 0u;

		uint32_t getSampleQualityLevelCount(const DXGI_FORMAT format, const uint32_t sampleLevel)
		{
			const uint32_t index = static_cast<uint32_t>(format);

			if (index >= FMT::formatTableLength || sampleLevel >= sampleLevelCount)
			{
				return 0u;
			}

			return sampleQualityLevelCountTable[index][sampleLevel];
		}

		uint32_t getBits(const uint32_t maxValue)
		{
			if (maxValue == 0u)
			{
				return 0u;
			}

			const uint32_t index = Utils::Math::bitScanReverse(maxValue);

			if (index == UINT32_MAX)
			{
				THROWLOG(LOGERROR() << "无法计算有效比特位");
			}

			return index + 1u;
		}
	}

	namespace Internal
	{
		void initialize()
		{
			CD3DX12FeatureSupport featureSupport;

			featureSupport.Init(GraphicsDevice::get());

			for (uint32_t formatIndex = 0u; formatIndex < FMT::formatTableLength; formatIndex++)
			{
				const DXGI_FORMAT format = static_cast<DXGI_FORMAT>(formatIndex);

				D3D12_FORMAT_SUPPORT1 support1 = {};

				D3D12_FORMAT_SUPPORT2 support2 = {};

				if (FAILED(featureSupport.FormatSupport(format, support1, support2)))
				{
					continue;
				}

				if ((support1 &
				     (D3D12_FORMAT_SUPPORT1_RENDER_TARGET | D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL)) == 0)
				{
					continue;
				}

				//单采样总是有效
				sampleQualityLevelCountTable[formatIndex][0] = 1u;

				for (uint32_t sampleLevel = 1u; sampleLevel < sampleLevelCount; sampleLevel++)
				{
					const uint32_t sampleCount = 1u << sampleLevel;

					UINT numQualityLevels = 0u;

					if (SUCCEEDED(featureSupport.MultisampleQualityLevels(
							format,
							sampleCount,
							D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE,
							numQualityLevels)))
					{
						sampleQualityLevelCountTable[formatIndex][sampleLevel] = numQualityLevels;
					}
				}
			}

			maxSampleCount = 1u;

			maxQuality = 0u;

			for (uint32_t formatIndex = 0u; formatIndex < FMT::formatTableLength; formatIndex++)
			{
				for (uint32_t sampleLevel = 0u; sampleLevel < sampleLevelCount; sampleLevel++)
				{
					const uint32_t qualityLevelCount = sampleQualityLevelCountTable[formatIndex][sampleLevel];

					if (qualityLevelCount == 0u)
					{
						continue;
					}

					const uint32_t sampleCount = 1u << sampleLevel;

					if (sampleCount > maxSampleCount)
					{
						maxSampleCount = sampleCount;
					}

					const uint32_t quality = qualityLevelCount - 1u;

					if (quality > maxQuality)
					{
						maxQuality = quality;
					}
				}
			}

			const uint32_t maxSampleCountIndex = Utils::Math::bitScanForward(maxSampleCount);

			if (maxSampleCountIndex == UINT32_MAX)
			{
				THROWLOG(LOGERROR() << "无法计算采样数索引");
			}

			sampleCountBits = getBits(maxSampleCountIndex);

			sampleQualityBits = getBits(maxQuality);

			LOGENGINE() << "最高支持的多重采样数" << maxSampleCount << "采样数索引位数" << sampleCountBits;
			LOGENGINE() << "最高支持的多重采样质量索引" << maxQuality << "质量索引位数" << sampleQualityBits;
		}

		uint32_t getMaxSampleCount()
		{
			return maxSampleCount;
		}
	}

	bool isValidSampleCount(const uint32_t sampleCount)
	{
		return sampleCount != 0u && (sampleCount & (sampleCount - 1u)) == 0u && sampleCount <= maxSampleCount;
	}

	bool isValidSampleQuality(const uint32_t sampleQuality)
	{
		return sampleQuality <= maxQuality;
	}

	bool isValidSampleCount(const DXGI_FORMAT format, const uint32_t sampleCount)
	{
		if (sampleCount == 0u || (sampleCount & (sampleCount - 1u)) != 0u)
		{
			return false;
		}

		const uint32_t sampleLevel = Utils::Math::bitScanForward(sampleCount);

		if (sampleLevel == UINT32_MAX || sampleLevel >= sampleLevelCount)
		{
			return false;
		}

		return getSampleQualityLevelCount(format, sampleLevel) != 0u;
	}

	bool isValidSampleQuality(const DXGI_FORMAT format,
	                          const uint32_t sampleCount,
	                          const uint32_t sampleQuality)
	{
		if (sampleCount == 0u || (sampleCount & (sampleCount - 1u)) != 0u)
		{
			return false;
		}

		const uint32_t sampleLevel = Utils::Math::bitScanForward(sampleCount);

		if (sampleLevel == UINT32_MAX || sampleLevel >= sampleLevelCount)
		{
			return false;
		}

		const uint32_t qualityLevelCount = getSampleQualityLevelCount(format, sampleLevel);

		return qualityLevelCount != 0u && sampleQuality < qualityLevelCount;
	}

	uint32_t getSampleCount(const uint32_t sampleLevel)
	{
		if (sampleLevel > getMaxSampleLevel())
		{
			THROWLOG(LOGERROR() << "多重采样等级不能超过设备的支持上限(" << getMaxSampleLevel()
			                    << ")非法的多重采样等级：" << sampleLevel);
		}

		return 1u << sampleLevel;
	}

	uint32_t getSampleCountIndex(const uint32_t sampleCount)
	{
		return Utils::Math::bitScanForward(sampleCount);
	}

	uint32_t getSampleQualityIndex(const uint32_t sampleQuality)
	{
		return sampleQuality;
	}

	uint32_t getSampleCountBits()
	{
		return sampleCountBits;
	}

	uint32_t getSampleQualityBits()
	{
		return sampleQualityBits;
	}

	uint32_t getMaxSampleLevel()
	{
		return Utils::Math::bitScanForward(maxSampleCount);
	}

	uint32_t getMaxSampleQuality()
	{
		return maxQuality;
	}

	uint32_t getMaxSampleLevel(const DXGI_FORMAT format)
	{
		for (uint32_t sampleLevel = sampleLevelCount; sampleLevel > 0u; sampleLevel--)
		{
			if (getSampleQualityLevelCount(format, sampleLevel - 1u) != 0u)
			{
				return sampleLevel - 1u;
			}
		}

		return 0u;
	}

	uint32_t getMaxSampleQuality(const DXGI_FORMAT format, const uint32_t sampleCount)
	{
		if (sampleCount == 0u || (sampleCount & (sampleCount - 1u)) != 0u)
		{
			return 0u;
		}

		const uint32_t sampleLevel = Utils::Math::bitScanForward(sampleCount);

		if (sampleLevel == UINT32_MAX || sampleLevel >= sampleLevelCount)
		{
			return 0u;
		}

		const uint32_t qualityLevelCount = getSampleQualityLevelCount(format, sampleLevel);

		return qualityLevelCount == 0u ? 0u : qualityLevelCount - 1u;
	}
}
