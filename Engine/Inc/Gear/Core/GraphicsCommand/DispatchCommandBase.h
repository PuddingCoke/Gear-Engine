#ifndef _GEAR_CORE_DISPATCHCOMMANDBASE_H_
#define _GEAR_CORE_DISPATCHCOMMANDBASE_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	template<bool DispatchGrp>
	class DispatchCommandBase : public GraphicsCommand, public CommandPool<DispatchCommandBase<DispatchGrp>>
	{
	public:

		void set(const uint32_t dispatchCountXParam,
		         const uint32_t dispatchCountYParam,
		         const uint32_t dispatchCountZParam)
		{
			dispatchCountX = dispatchCountXParam;

			dispatchCountY = dispatchCountYParam;

			dispatchCountZ = dispatchCountZParam;
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			if constexpr (DispatchGrp)
			{
				executer.dispatchGrp(dispatchCountX, dispatchCountY, dispatchCountZ);
			}
			else
			{
				executer.dispatchDim(dispatchCountX, dispatchCountY, dispatchCountZ);
			}
		}

	private:

		uint32_t dispatchCountX;

		uint32_t dispatchCountY;

		uint32_t dispatchCountZ;
	};

	using DispatchDimCommand = DispatchCommandBase<false>;

	using DispatchGrpCommand = DispatchCommandBase<true>;

}

#endif // _GEAR_CORE_DISPATCHCOMMANDBASE_H_
