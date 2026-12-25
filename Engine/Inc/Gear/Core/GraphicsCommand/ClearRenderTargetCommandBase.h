#ifndef _GEAR_CORE_CLEARRENDERTARGETCOMMANDBASE_H_
#define _GEAR_CORE_CLEARRENDERTARGETCOMMANDBASE_H_

#include "ClearCommandDesc.h"

#include "GraphicsCommand.h"

namespace Gear::Core
{
	template<bool ClearDefRenderTarget>
	class ClearRenderTargetCommandBase :
		public GraphicsCommand,
		public CommandPool<ClearRenderTargetCommandBase<ClearDefRenderTarget>>
	{
	public:

		template<bool D = ClearDefRenderTarget>
			requires(!D)
		void set(const ClearRenderTargetDesc& descParam)
		{
			data = descParam;
		}

		template<bool D = ClearDefRenderTarget>
			requires(D)
		void set(const float clearValueParam[4])
		{
			memcpy(data.clearValue, clearValueParam, sizeof(float) * _countof(data.clearValue));
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			if constexpr (ClearDefRenderTarget)
			{
				executer.clearDefRenderTarget(data.clearValue);
			}
			else
			{
				executer.clearRenderTarget(data);
			}
		}

	private:

		ClearRenderTargetDesc data{};
	};

	using ClearRenderTargetCommand = ClearRenderTargetCommandBase<false>;

	using ClearDefRenderTargetCommand = ClearRenderTargetCommandBase<true>;

}

#endif
