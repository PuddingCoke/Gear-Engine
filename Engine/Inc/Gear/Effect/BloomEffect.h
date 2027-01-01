#pragma once

#ifndef _GEAR_EFFECT_BLOOMEFFECT_H_
#define _GEAR_EFFECT_BLOOMEFFECT_H_

#include <Gear/Resource/SwapTexture.h>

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

		void setTentRadius(const float radius);

	private:

		void processCod(RenderTextureView& inputTexture);

		RenderTextureViewPtr outputTexture;

		ShaderPtr bloomThresholdDownSample;

		GraphicsStatePtr bloomThresholdDownSampleState;

		ShaderPtr bloomDownSample;

		GraphicsStatePtr bloomDownSampleState;

		ShaderPtr bloomUpSample;

		GraphicsStatePtr bloomUpSampleState;

		ShaderPtr bloomFinal;

		GraphicsStatePtr bloomFinalState;

		RenderTextureViewPtr lensDirtTexture;

		SwapTexturePtr swapTexture[blurSteps];

		struct BloomParam
		{
			float threshold;
			float intensity;
			float softThreshold;
			float lensDirtIntensity;
		} bloomParam;

		bool useKarisAverage = true;

		float tentRadius = 2.f;
	};
}

#endif // !_GEAR_EFFECT_BLOOMEFFECT_H_
