#ifndef _GEAR_CORE_CLEARUNORDEREDACCESSCOMMANDBASE_H_
#define _GEAR_CORE_CLEARUNORDEREDACCESSCOMMANDBASE_H_

#include "ClearCommandDesc.h"

#include "GraphicsCommand.h"

namespace Gear::Core
{
	class ClearUnorderedAccessCommandBase :
		public GraphicsCommand,
		public CommandPool<ClearUnorderedAccessCommandBase>
	{
	public:

		void set(const ClearUnorderedAccessDesc& descParam)
		{
			data = descParam;
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			executer.clearUnorderedAccess(data);
		}

	private:

		ClearUnorderedAccessDesc data{};
	};

	using ClearUnorderedAccessCommand = ClearUnorderedAccessCommandBase;

}

#endif // !_GEAR_CORE_CLEARUNORDEREDACCESSCOMMANDBASE_H_
