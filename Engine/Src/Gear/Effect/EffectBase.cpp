#include <Gear/Effect/EffectBase.h>

namespace Gear::Effect
{
	EffectBase::EffectBase(ResourceManager& refResManager) :
		resManager(&refResManager),
		context(refResManager.getGraphicsContext())
	{
	}

	EffectBase::~EffectBase()
	{
	}
}
