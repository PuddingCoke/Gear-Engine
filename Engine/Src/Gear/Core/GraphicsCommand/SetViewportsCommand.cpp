#include <Gear/Core/GraphicsCommand/SetViewportsCommand.h>

namespace Gear::Core
{

	void SetViewportsCommand::set(const uint64_t viewportsPtrOffsetParam,
	                              const uint32_t numViewportsParam)
	{
		viewportsPtrOffset = viewportsPtrOffsetParam;

		numViewports = numViewportsParam;
	}

	void SetViewportsCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.setViewports(viewportsPtrOffset, numViewports);
	}

}
