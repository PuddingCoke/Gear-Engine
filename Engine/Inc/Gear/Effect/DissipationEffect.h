#pragma once

#ifndef _GEAR_EFFECT_DISSIPATIONEFFECT_H_
#define _GEAR_EFFECT_DISSIPATIONEFFECT_H_

#include "EffectBase.h"

namespace Gear::Effect
{
	CREATESAFETYPE(DissipationEffect);

	class DissipationEffect : public EffectBase
	{
	public:

		static DissipationEffectPtr create(ResourceManager& refResManager,
		                                   const uint32_t width,
		                                   const uint32_t height);

		DissipationEffect(ResourceManager& refResManager,
		                  const uint32_t width,
		                  const uint32_t height);

		~DissipationEffect();

		//对支持UAV的纹理原地执行衰减
		void process(RenderTextureView& inOutTexture) const;

		//通过全屏RTV渲染将输入纹理衰减后写入输出纹理
		void process(RenderTextureView& inputTexture, RenderTextureView& outputTexture) const;

		void imGuiCall() override;

		void imGuiCall(const char* const windowName);

		void setDissipationSpeed(const float dissipationSpeed);

	private:

		struct DissipationParam
		{
			float dissipationSpeed;
			uint32_t numChannels;
		} dissipationParam;

		ComputeStatePtr dissipationCSState;

		ShaderPtr dissipationPS;

		GraphicsStatePtr dissipationPSState;
	};
}

#endif // !_GEAR_EFFECT_DISSIPATIONEFFECT_H_
