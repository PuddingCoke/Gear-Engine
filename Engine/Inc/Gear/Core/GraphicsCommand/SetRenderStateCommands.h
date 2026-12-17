#pragma once

#ifndef _GEAR_CORE_SETRENDERSTATECOMMANDS_H_
#define _GEAR_CORE_SETRENDERSTATECOMMANDS_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class SetBlendStateCommand : public GraphicsCommand, public CommandPool<SetBlendStateCommand>
	{
	public:

		void set(const uint32_t blendStateIdParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		uint32_t blendStateId;
	};

	class SetRasterizerStateCommand : public GraphicsCommand, public CommandPool<SetRasterizerStateCommand>
	{
	public:

		void set(const uint32_t rasterizerStateIdParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		uint32_t rasterizerStateId;
	};

	class SetDepthStencilStateCommand : public GraphicsCommand, public CommandPool<SetDepthStencilStateCommand>
	{
	public:

		void set(const uint32_t depthStencilStateIdParam);

		void execute(GraphicsCommandExecuter& executer) override;

	private:

		uint32_t depthStencilStateId;
	};
}

#endif // !_GEAR_CORE_SETRENDERSTATECOMMANDS_H_
