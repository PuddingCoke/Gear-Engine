#ifndef _GEAR_CORE_SETSHADERCONSTANTBUFFERCOMMAND_H_
#define _GEAR_CORE_SETSHADERCONSTANTBUFFERCOMMAND_H_

#include "GraphicsCommand.h"

namespace Gear::Core
{
	template<D3D12Core::ShaderType ShaderType>
	class SetShaderConstantBufferCommand :
		public GraphicsCommand,
		public CommandPool<SetShaderConstantBufferCommand<ShaderType>>
	{
	public:

		void set(const Resource::ConstantBufferDesc& constantBufferDescParam)
		{
			constantBufferDesc = constantBufferDescParam;
		}

		void execute(GraphicsCommandExecuter& executer) override
		{
			executer.setConstantBuffer<ShaderType>(constantBufferDesc.transitionDesc,
			                                       constantBufferDesc.gpuAddress);
		}

	private:

		Resource::ConstantBufferDesc constantBufferDesc;
	};

}

#endif // _GEAR_CORE_SETSHADERCONSTANTBUFFERCOMMAND_H_
