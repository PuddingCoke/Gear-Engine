#ifndef _GEAR_CORE_SETRENDERTARGETSCOMMANDBASE_H_
#define _GEAR_CORE_SETRENDERTARGETSCOMMANDBASE_H_

#include <Gear/Resource/PipelineResourceDesc.h>

#include "GraphicsCommand.h"

namespace Gear::Core
{
	template<bool SetDefRenderTarget>
	class SetRenderTargetsCommandBase :
		public GraphicsCommand,
		public CommandPool<SetRenderTargetsCommandBase<SetDefRenderTarget>>
	{
	public:

		void set(const uint64_t renderTargetDescsPtrOffsetParam,
		         const uint64_t renderTargetHandlesPtrOffsetParam,
		         const uint64_t renderTargetFormatsPtrOffsetParam,
		         const uint32_t numRenderTargetsDescsParam,
		         const Resource::DepthStencilDesc& depthStencilDescParam)
		{
			renderTargetDescsPtrOffset = renderTargetDescsPtrOffsetParam;

			renderTargetHandlesPtrOffset = renderTargetHandlesPtrOffsetParam;

			renderTargetFormatsPtrOffset = renderTargetFormatsPtrOffsetParam;

			numRenderTargetsDescs = numRenderTargetsDescsParam;

			depthStencilDesc = depthStencilDescParam;
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			if constexpr (SetDefRenderTarget)
			{
				executer.setDefRenderTarget(renderTargetFormatsPtrOffset);
			}
			else
			{
				executer.setRenderTargets(renderTargetDescsPtrOffset,
				                          renderTargetHandlesPtrOffset,
				                          renderTargetFormatsPtrOffset,
				                          numRenderTargetsDescs,
				                          depthStencilDesc);
			}
		}

	private:

		uint64_t renderTargetDescsPtrOffset;

		uint64_t renderTargetHandlesPtrOffset;

		uint64_t renderTargetFormatsPtrOffset;

		uint32_t numRenderTargetsDescs;

		Resource::DepthStencilDesc depthStencilDesc;
	};

	using SetRenderTargetsCommand = SetRenderTargetsCommandBase<false>;

	using SetDefRenderTargetCommand = SetRenderTargetsCommandBase<true>;

}

#endif // _GEAR_CORE_SETRENDERTARGETSCOMMANDBASE_H_
