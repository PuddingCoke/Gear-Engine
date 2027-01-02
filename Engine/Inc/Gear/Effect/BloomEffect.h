#pragma once

#ifndef _GEAR_EFFECT_BLOOMEFFECT_H_
#define _GEAR_EFFECT_BLOOMEFFECT_H_

#include <Gear/Resource/RenderTextureView.h>

#include <Gear/Utils/Math.h>

#include "EffectBase.h"

namespace Gear::Effect
{
	CREATESAFETYPE(BloomEffect);

	class BloomEffect : public EffectBase
	{
	public:

		static constexpr uint32_t blurSteps = 6;

		static BloomEffectPtr create(ResourceManager& refResManager,
		                             const uint32_t width,
		                             const uint32_t height);

		BloomEffect(ResourceManager& refResManager, const uint32_t width, const uint32_t height);

		~BloomEffect();

		RenderTextureView* process(RenderTextureView& inputTexture);

		void imGuiCall() override;

		void setThreshold(const float threshold);

		void setIntensity(const float intensity);

		void setSoftThreshold(const float softThreshold);

		void setUseKarisAverage(const bool enabled);

		void setStrengthTweak(const float tweak);

		void setUseFinalTentFilter(const bool enabled);

		void setTentRadius(const float radius);

	private:

		void processCod(RenderTextureView& inputTexture);

		RenderTextureViewPtr outputTexture;

		RenderTextureViewPtr bloomMipChain;

		uint32_t mipCount = blurSteps;

		ShaderPtr bloomThresholdDownSample;

		GraphicsStatePtr bloomThresholdDownSampleState;

		ShaderPtr bloomDownSample;

		GraphicsStatePtr bloomDownSampleState;

		ShaderPtr bloomUpSample;

		GraphicsStatePtr bloomUpSampleState;

		ShaderPtr bloomComposite;

		GraphicsStatePtr bloomCompositeState;

		RenderTextureViewPtr lensDirtTexture;

		struct BloomParam
		{
			float threshold;
			float intensity;
			float softThreshold;
			float lensDirtIntensity;
		} bloomParam;

		bool useKarisAverage = true;

		float strengthTweak = 0.75f;

		float tentRadius = 1.3f;

		// 默认合成阶段使用双线性采样；开启后额外做 3x3 tent，观感更柔和朦胧，
		// 但全分辨率下采样次数从 1 次增加到 9 次，开销更高
		bool useFinalTentFilter = false;
	};
}

#endif // !_GEAR_EFFECT_BLOOMEFFECT_H_
