#include <Gear/Core/GraphicsCommand/UpdateTextureCommand.h>

namespace Gear::Core
{
	void UpdateTextureCommand::set(const Resource::TextureUpdateDesc& updateDescParam)
	{
		updateDesc = updateDescParam;
	}

	void UpdateTextureCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.updateResource(updateDesc);
	}
}
