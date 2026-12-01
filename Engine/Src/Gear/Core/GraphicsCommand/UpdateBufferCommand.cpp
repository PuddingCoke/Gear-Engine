#include <Gear/Core/GraphicsCommand/UpdateBufferCommand.h>

namespace Gear::Core
{

	void UpdateBufferCommand::set(const Resource::BufferUpdateDesc& updateDescParam)
	{
		updateDesc = updateDescParam;
	}

	void UpdateBufferCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.updateResource(updateDesc);
	}

}
