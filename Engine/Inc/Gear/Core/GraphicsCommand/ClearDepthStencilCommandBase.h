#ifndef _GEAR_CORE_CLEARDEPTHSTENCILCOMMANDBASE_H_
#define _GEAR_CORE_CLEARDEPTHSTENCILCOMMANDBASE_H_

#include "ClearCommandDesc.h"

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class ClearDepthStencilCommandBase :
		public GraphicsCommand,
		public CommandPool<ClearDepthStencilCommandBase>
	{
	public:

		void set(const ClearDepthStencilDesc& descParam)
		{
			data = descParam;
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			executer.clearDepthStencil(data);
		}

	private:

		ClearDepthStencilDesc data{};
	};

	using ClearDepthStencilCommand = ClearDepthStencilCommandBase;

}

#endif
