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

		void imGuiCall() override;

		void imGuiCall(const char* const windowName);

		void setDissipationSpeed(const float dissipationSpeed);

	private:

		struct DissipationParam
		{
			float dissipationSpeed;
		} dissipationParam;

		ComputeStatePtr dissipationFloatState;

		ComputeStatePtr dissipationFloat2State;

		ComputeStatePtr dissipationFloat4State;
	};
}

#endif // !_GEAR_EFFECT_DISSIPATIONEFFECT_H_
