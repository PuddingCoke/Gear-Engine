#include <Gear/Core/GraphicsCommand/UpdateBufferCommand.h>

namespace Gear::Core
{

	void UpdateBufferCommand::set(const Resource::UpdateStruct& updateStructParam)
	{
		updateStruct = updateStructParam;
	}

	void UpdateBufferCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.updateBuffer(updateStruct);
	}

}
