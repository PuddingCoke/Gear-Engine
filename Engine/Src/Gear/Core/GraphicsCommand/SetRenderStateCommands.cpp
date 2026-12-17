#include <Gear/Core/GraphicsCommand/SetRenderStateCommands.h>

namespace Gear::Core
{
	void SetBlendStateCommand::set(const uint32_t blendStateIdParam)
	{
		blendStateId = blendStateIdParam;
	}

	void SetBlendStateCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.setBlendState(blendStateId);
	}

	void SetRasterizerStateCommand::set(const uint32_t rasterizerStateIdParam)
	{
		rasterizerStateId = rasterizerStateIdParam;
	}

	void SetRasterizerStateCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.setRasterizerState(rasterizerStateId);
	}

	void SetDepthStencilStateCommand::set(const uint32_t depthStencilStateIdParam)
	{
		depthStencilStateId = depthStencilStateIdParam;
	}

	void SetDepthStencilStateCommand::execute(GraphicsCommandExecuter& executer)
	{
		executer.setDepthStencilState(depthStencilStateId);
	}
}
