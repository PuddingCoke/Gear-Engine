#include <Gear/Core/GraphicsCommand/SetScissorRectsCommand.h>

namespace Gear::Core
{

	void SetScissorRectsCommand::set(const uint64_t scissorRectsPtrOffsetParam,
	                                 const uint32_t numScissorRectsParam)
	{
		scissorRectsPtrOffset = scissorRectsPtrOffsetParam;

		numScissorRects = numScissorRectsParam;
	}

	void SetScissorRectsCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.setScissorRects(scissorRectsPtrOffset, numScissorRects);
	}

}
